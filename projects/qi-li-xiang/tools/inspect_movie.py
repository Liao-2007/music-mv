"""Check constant presentation cadence, dimensions and audio length."""

from pathlib import Path
import subprocess, json, sys


def probe(*args):
    return json.loads(
        subprocess.check_output(
            ["ffprobe", "-v", "error", "-of", "json", *args, sys.argv[1]]
        )
    )


streams = probe("-show_streams")["streams"]
v = streams[0]
a = next((s for s in streams if s["codec_type"] == "audio"), None)
assert (
    v["codec_name"] == "h264"
    and v["pix_fmt"] == "yuv420p"
    and v["color_space"] == "bt709"
)
assert v["width"] * 9 == v["height"] * 16
assert v["avg_frame_rate"] == v["r_frame_rate"] == "30/1"
frames = 90 if "--smoke" in sys.argv else 8976
assert int(v["nb_frames"]) == frames and abs(float(v["duration"]) - frames / 30) < 0.001
if "--smoke" not in sys.argv and "--silent" not in sys.argv:
    assert (
        a
        and a["codec_name"] == "aac"
        and a["channels"] == 2
        and abs(float(a["duration"]) - frames / 30) < 0.025
    )
else:
    assert not a
packets = probe(
    "-show_packets",
    "-select_streams",
    "v:0",
    "-show_entries",
    "packet=pts,duration,size",
)["packets"]
assert len(packets) == frames and len({p["duration"] for p in packets}) == 1
for i, p in enumerate(sorted(packets, key=lambda p: int(p["pts"]))):
    assert i * int(p["duration"]) == int(p["pts"]) and int(p["size"]) > 0
print(
    Path(sys.argv[1]).name,
    v["width"],
    v["height"],
    v["duration"],
    v["nb_frames"],
    v["bit_rate"],
    "OK",
)
