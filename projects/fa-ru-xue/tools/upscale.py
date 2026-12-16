"""Build two 4× BT.709 plates from each stacked storyboard, with tiled SRVGG inference."""

import argparse
import collections
import io
import os
import pickle
import time
import zipfile
from pathlib import Path

import cv2
import numpy as np
import onnxruntime as ort
from assets import asset
from onnx import helper as h
from onnx import numpy_helper as nh

cv2.setNumThreads(1)
# Only load the pinned archive, with a minimal reader for its float tensors.
z = zipfile.ZipFile(asset("model"))


class Reader(pickle.Unpickler):
    def find_class(self, mod, typ):
        return {
            ("collections", "OrderedDict"): collections.OrderedDict,
            ("torch", "FloatStorage"): "float",
            ("torch._utils", "_rebuild_tensor_v2"): lambda ar, start, shape, *x: ar[start:].reshape(
                shape
            ),
        }[mod, typ]

    def persistent_load(self, pid):
        return np.frombuffer(z.read("archive/data/" + str(pid[2])), dtype="<f4").copy()


params = Reader(io.BytesIO(z.read("archive/data.pkl"))).load()["params"]
nodes = []
weights = []
var = "in"
for i in range(len(params)):
    name = f"body.{i}."
    w = params.get(name + "weight")
    if w is None:
        break
    out = f"f{i}"
    if w.ndim == 4:
        weights.extend(
            [nh.from_array(w, name + "weight"), nh.from_array(params[name + "bias"], name + "bias")]
        )
        nodes.append(
            h.make_node(
                "Conv",
                [var, name + "weight", name + "bias"],
                [out],
                kernel_shape=[3, 3],
                pads=[1] * 4,
            )
        )
    else:
        weights.append(nh.from_array(w.reshape(-1, 1, 1), name + "weight"))
        nodes.append(h.make_node("PRelu", [var, name + "weight"], [out]))
    var = out
nodes.append(h.make_node("DepthToSpace", [var], ["out"], blocksize=4, mode="CRD"))
model = h.make_model(
    h.make_graph(
        nodes,
        "anime",
        [h.make_tensor_value_info("in", 1, [1, 3, "h", "w"])],
        [h.make_tensor_value_info("out", 1, [1, 3, "H", "W"])],
        weights,
    ),
    opset_imports=[h.make_opsetid("", 14)],
    ir_version=9,
)
session = ort.SessionOptions()
session.intra_op_num_threads = 2
session.inter_op_num_threads = 1
net = ort.InferenceSession(model.SerializeToString(), session, providers=["CPUExecutionProvider"])


def convert(path):
    bgr = cv2.imread(str(path))
    if bgr is None or bgr.shape != (1254, 1254, 3):
        raise ValueError(f"Expected a 1254 x 1254 storyboard: {path}")
    hh = bgr.shape[0]
    root = path.stem
    m = hh // 2
    # The strongest horizontal discontinuity locates the border, not always row 627.
    changes = np.abs(bgr[m - 24 : m + 24].astype("f") - bgr[m - 25 : m + 23]).mean(axis=(1, 2))
    mid = m - 24 + np.argmax(changes)
    print(path, bgr.shape, mid, round(changes.max(), 2), flush=True)
    for idx, im in enumerate((bgr[4 : mid - 4, 3:-3], bgr[mid + 4 : -4, 3:-3])):
        start = time.time()
        H, W = im.shape[:2]
        base = cv2.resize(im, (W * 4, H * 4), interpolation=cv2.INTER_CUBIC)
        rgb = im[:, :, ::-1].astype("f") / 255
        stride = 282
        for y in range(0, H, stride):
            for x in range(0, W, stride):
                a = max(0, y - 12)
                b = max(0, x - 12)
                inp = rgb[a : y + stride + 12, b : x + stride + 12].transpose(2, 0, 1)[None].copy()
                r = net.run(None, {"in": inp})[0][0].transpose(1, 2, 0)[:, :, ::-1]
                dest = base[4 * y : 4 * (y + stride), 4 * x : 4 * (x + stride)]
                r = r[
                    (y - a) * 4 : (y - a) * 4 + dest.shape[0],
                    (x - b) * 4 : (x - b) * 4 + dest.shape[1],
                ]
                # The network predicts a residual. Restore the nearest-neighbor base
                # before mixing 66% neural output and 34% bicubic to retain paper grain.
                nearest = cv2.resize(
                    inp[0].transpose(1, 2, 0)[:, :, ::-1],
                    None,
                    fx=4,
                    fy=4,
                    interpolation=cv2.INTER_NEAREST,
                )[
                    (y - a) * 4 : (y - a) * 4 + dest.shape[0],
                    (x - b) * 4 : (x - b) * 4 + dest.shape[1],
                ]
                dest[:] = np.clip((r + nearest) * 168.3 + dest * 0.34 + 0.5, 0, 255).astype("uint8")
        # BT.709 limited range
        yuv = cv2.transform(
            base,
            np.array(
                [
                    [0.062, 0.614, 0.183, 16],
                    [0.439, -0.339, -0.1006, 128],
                    [-0.0403, -0.3989, 0.4392, 128],
                ],
                dtype=np.float32,
            ),
        )
        f = "plates/" + root + str(idx)
        with open(f + ".tmp", "wb") as stream:
            np.array([W * 4, H * 4], "<i4").tofile(stream)
            yuv[:, :, 0].copy().tofile(stream)
            for j in [1, 2]:
                cv2.resize(yuv[:, :, j], (W * 2, H * 2), interpolation=cv2.INTER_AREA).tofile(
                    stream
                )
        os.replace(f + ".tmp", f + ".yuv")

        print(f, round(time.time() - start, 2), flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "images", nargs="*", type=Path, help="PNG storyboards; defaults to art/*.png"
    )
    parser.add_argument("--force", action="store_true")
    args = parser.parse_args()
    Path("plates").mkdir(exist_ok=True)
    for image in args.images or sorted(Path("art").glob("*.png")):
        outputs = [Path("plates") / (image.stem + str(k) + ".yuv") for k in (0, 1)]
        if args.force or not all(
            p.is_file() and p.stat().st_mtime_ns >= image.stat().st_mtime_ns for p in outputs
        ):
            convert(image)
