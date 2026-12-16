import json
import subprocess as sp
import sys
from pathlib import Path

import numpy as np


def ffprobe(path):
    o = json.loads(
        sp.check_output(
            [
                "ffprobe",
                "-hide_banner",
                "-v",
                "error",
                "-of",
                "json",
                "-show_streams",
                "-show_format",
                path,
            ]
        )
    )
    assert len(o["streams"]) == 2
    v, a = o["streams"]
    assert v["avg_frame_rate"] == v["r_frame_rate"] == "30/1" and v["nb_frames"] == "8978"
    assert v["codec_name"] == "h264" and v["pix_fmt"] == "yuv420p" and v["color_space"] == "bt709"
    assert a["codec_name"] == "aac" and a["sample_rate"] == "44100" and a["channels"] == 2
    assert (
        abs(float(v["duration"]) - float(a["duration"])) < 0.034
        and abs(float(a["duration"]) - 299.241) < 0.034
    )
    assert float(v["start_time"]) == 0 and abs(float(a["start_time"])) < 0.00001
    print(
        Path(path).name,
        len(o["streams"]),
        v["width"],
        v["height"],
        v["codec_name"],
        v["profile"],
        v["nb_frames"],
        v["avg_frame_rate"],
        v["duration"],
        a["codec_name"],
        a["bit_rate"],
        a["sample_rate"],
        a["channels"],
        a["duration"],
        o["format"]["size"],
        flush=True,
    )
    p = Path(path)
    assert p.stat().st_size > 16384000
    with p.open("rb") as f:
        head = f.read(1048576)
        assert 0 < head.index(b"moov") < head.index(b"mdat")
    assert (v["width"], v["height"]) in [(3840, 2160), (1280, 720)]
    return int(v["width"])


def audio(path):
    raw = sp.check_output(
        [
            "ffmpeg",
            "-xerror",
            "-v",
            "error",
            "-i",
            path,
            "-map",
            "0:a:0",
            "-ac",
            "1",
            "-ar",
            "16000",
            "-f",
            "f32le",
            "pipe:1",
        ]
    )
    a = np.fromfile("build/track.raw", "f")
    b = np.frombuffer(raw, dtype="f")
    print("audio samples", len(a), len(b), "duration", abs(len(a) - len(b)) / 16000, "s")
    for x in (5, 35, 69, 147, 186, 216, 275, 291):
        first = x * 16000
        last = first + 16000 * 4
        s = a[first:last]
        m = b[first:last]
        sim = np.dot(s, m) / np.sqrt(np.dot(s, s) * np.dot(m, m))
        print(f"audio correlation at {x}s", round(float(sim), 7))
        assert sim > 0.97


if __name__ == "__main__":
    w = ffprobe(sys.argv[1])
    assert w == int(sys.argv[2])
    audio(sys.argv[1])
