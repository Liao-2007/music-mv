"""Report only stream properties and checksums, without file paths or tags."""

import argparse
import json
from fractions import Fraction
from pathlib import Path
import subprocess

from verify import sha256


def probe(path, *args):
    return json.loads(
        subprocess.check_output(
            ["ffprobe", "-v", "error", *args, "-of", "json", str(path)]
        )
    )


def inspect(path, decode):
    fields = (
        "stream=codec_name,codec_type,profile,width,height,pix_fmt,color_range,"
        "color_space,color_primaries,color_transfer,r_frame_rate,avg_frame_rate,"
        "time_base,sample_rate,channels,start_time,duration,bit_rate,nb_frames"
    )
    info = probe(path, "-show_entries", fields)
    video, audio = info["streams"]
    if video["codec_type"] != "video" or audio["codec_type"] != "audio":
        raise ValueError("Expected video followed by audio")
    packets = probe(
        path, "-select_streams", "v:0", "-show_entries", "packet=pts,duration"
    )["packets"]
    step = 1 / Fraction(video["avg_frame_rate"]) / Fraction(video["time_base"])
    for i, pkt in enumerate(sorted(packets, key=lambda p: int(p["pts"]))):
        if int(pkt["pts"]) != i * step or int(pkt["duration"]) != step:
            raise ValueError(f"Nonuniform presentation timestamp at {i}")
    if len(packets) != int(video["nb_frames"]):
        raise ValueError("Frame count mismatch")
    audio_hash = (
        subprocess.check_output(
            [
                "ffmpeg",
                "-v",
                "error",
                "-i",
                str(path),
                "-map",
                "0:a:0",
                "-c:a",
                "copy",
                "-f",
                "hash",
                "-hash",
                "sha256",
                "-",
            ],
            text=True,
        )
        .strip()
        .split("=")[1]
    )
    if decode:
        subprocess.run(
            [
                "ffmpeg",
                "-nostdin",
                "-v",
                "error",
                "-xerror",
                "-threads",
                "2",
                "-i",
                str(path),
                "-map",
                "0:v:0",
                "-map",
                "0:a:0",
                "-f",
                "null",
                "-",
            ],
            check=True,
        )
    for key in ("avg_frame_rate", "r_frame_rate"):
        audio.pop(key, None)
    return dict(
        bytes=path.stat().st_size,
        sha256=sha256(path),
        audio_payload_sha256=audio_hash,
        video=video,
        audio=audio,
        uniform_video_packets=len(packets),
        full_decode=decode,
    )


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("video", type=Path)
    parser.add_argument("--decode", action="store_true")
    opts = parser.parse_args()
    print(json.dumps(inspect(opts.video.resolve(), opts.decode), indent=2))
