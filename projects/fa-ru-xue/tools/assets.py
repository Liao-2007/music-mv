"""Fetch only the two inputs used by the original renderer. Verify before use."""

import argparse
import subprocess
import tempfile
from hashlib import sha256
from pathlib import Path

ASSETS = {
    "font": (
        "brush.ttf",
        "https://fonts.gstatic.com/l/font?kit=NaPecZTRCLxvwo41b4gvzkXaRMT0B2nc91k_M4WneREVFZY1Cg&skey=13c999d73b164fc8&v=v18",
        "e44ca76de1942bf7564f7039e5797048457ffbb9e6c50bb3a3ce499032eece15",
    ),
    "model": (
        "anime.pth",
        "https://github.com/xinntao/Real-ESRGAN/releases/download/v0.2.5.0/realesr-animevideov3.pth",
        "b8a8376811077954d82ca3fcf476f1ac3da3e8a68a4f4d71363008000a18b75d",
    ),
}


def asset(kind):
    name, url, expected = ASSETS[kind]
    path = Path("build") / name
    path.parent.mkdir(exist_ok=True)
    if not path.exists():
        print("Downloading", name, flush=True)
        with tempfile.TemporaryDirectory(dir=path.parent) as directory:
            tmp = Path(directory) / name
            subprocess.run(
                [
                    "curl",
                    "--proto",
                    "=https",
                    "--proto-redir",
                    "=https",
                    "-fsSL",
                    "--retry",
                    "3",
                    "--max-time",
                    "180",
                    "-o",
                    str(tmp),
                    url,
                ],
                check=True,
            )
            if sha256(tmp.read_bytes()).hexdigest() != expected:
                raise SystemExit(f"Unexpected checksum for {url}")
            tmp.replace(path)
    if sha256(path.read_bytes()).hexdigest() != expected:
        raise SystemExit(f"Invalid checksum for {path}. Expected {expected}")
    return path


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("kind", choices=ASSETS)
    print(asset(parser.parse_args().kind))
