"""Extract the 64 annotated frames from the local 1440p master in one decode."""

import csv
import subprocess
import sys
import tempfile
from pathlib import Path

from boards import ROOT, frame


def main():
    source = Path(sys.argv[1]).resolve(strict=True)
    output = Path(sys.argv[2]) if len(sys.argv) > 2 else ROOT / "build/frames"
    output.mkdir(parents=True, exist_ok=False)
    with (ROOT / "docs/boards.tsv").open(encoding="utf-8") as file:
        ordered = sorted(
            (frame(t), name) for name, t, *_ in csv.reader(file, delimiter="\t")
        )
    query = "+".join(f"eq(n\\,{index})" for index, _ in ordered)
    with tempfile.TemporaryDirectory(dir=output) as tmp:
        subprocess.run(
            [
                "ffmpeg",
                "-v",
                "error",
                "-xerror",
                "-threads",
                "2",
                "-i",
                str(source),
                "-an",
                "-vf",
                f"select={query},scale=1120:630:flags=lanczos:in_color_matrix=bt709",
                "-fps_mode",
                "vfr",
                "-q:v",
                "2",
                "-threads",
                "1",
                str(Path(tmp) / "%03d.jpg"),
            ],
            check=True,
        )
        for i, (_, name) in enumerate(ordered, 1):
            (Path(tmp) / f"{i:03d}.jpg").replace(output / f"{name}.jpg")


if __name__ == "__main__":
    main()
