"""Binary split + verified stored ZIPs + a Windows joiner and local download page."""

import argparse
import hashlib
import json
import zipfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
BASENAME = "FaRuXue-4K.mp4"
CHUNK = 2_000_000
PART = 214_000_000


def package(film, out):
    size = film.stat().st_size
    if not 0 < size <= PART * 100:
        raise ValueError("Expected a non-empty master with at most 100 parts")
    # Generate into a fresh directory so previous downloads remain untouched.
    out.mkdir(parents=True, exist_ok=False)
    hashes = []
    blocks = []
    original = hashlib.sha256()
    with film.open("rb") as source:
        for i in range(1, 1 + (size + PART - 1) // PART):
            name = f"{BASENAME}.{i:03}"
            amount = min(size - PART * (i - 1), PART)
            part = hashlib.sha256()
            with (
                zipfile.ZipFile(
                    out / f"FaRuXue-Part-{i:02}.zip", "x", compression=zipfile.ZIP_STORED
                ) as z,
                z.open(name, "w") as dest,
            ):
                for start in range(0, amount, CHUNK):
                    data = source.read(min(CHUNK, amount - start))
                    if not data:
                        raise OSError("Unexpected end of input")
                    blocks.append((len(data), hashlib.sha256(data).hexdigest()))
                    original.update(data)
                    part.update(data)
                    dest.write(data)
            hashes.append((name, amount, part.hexdigest()))
        if source.read(1):
            raise OSError("Input changed while packaging")
    # Reconstruct as a stream, using the exact sequence the BAT will use.
    joined = hashlib.sha256()
    for i, (name, n, want) in enumerate(hashes, 1):
        part = hashlib.sha256()
        with zipfile.ZipFile(out / f"FaRuXue-Part-{i:02}.zip") as z, z.open(name) as f:
            while data := f.read(CHUNK):
                joined.update(data)
                part.update(data)
        if part.hexdigest() != want:
            raise OSError(f"Wrong checksum for {name}")
    if joined.digest() != original.digest():
        raise OSError("Combined checksum mismatch")
    digest = joined.hexdigest()
    substitutions = {
        "COUNT": len(hashes),
        "SIZE": size,
        "N": len(blocks),
        "DIGEST": digest,
        "MB": f"{size / 1e6:.1f}",
        "INPUTS": "+".join(f'"{n}"' for n, _, _ in hashes),
        "CHECKS": "\n".join(
            f'call :check "{n}" {s} {d}\nif errorlevel 1 goto failed' for n, s, d in hashes
        ),
        "LINKS": "\n".join(
            f'<a href="/zip/{i}" download>第 {i} 卷</a>' for i in range(1, len(hashes) + 1)
        ),
    }

    def render(name):
        t = (HERE / name).read_text(encoding="utf-8")
        for key, value in substitutions.items():
            t = t.replace("@" + key + "@", str(value))
        return t

    bat = out / "Merge-FaRuXue-4K.bat"
    bat.write_bytes(render("merge.bat.in").replace("\n", "\r\n").encode("utf-8"))
    manifest = out / "FaRuXue-4K-SHA256.txt"
    manifest.write_bytes(
        "".join(f"{d}  {n}\r\n" for n, _, d in hashes + [(BASENAME, size, digest)]).encode("ascii")
    )
    with zipfile.ZipFile(out / "Merge-FaRuXue-4K.zip", "x", compression=zipfile.ZIP_DEFLATED) as z:
        for p in (bat, manifest):
            z.write(p, p.name)
    (out / "blocks.json").write_text(json.dumps(blocks), encoding="utf-8")
    (out / "index.html").write_text(render("index.html.in"), encoding="utf-8")
    print(f"{size} bytes, {len(hashes)} ZIPs, {len(blocks)} verified blocks, SHA-256 {digest}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("film", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    package(args.film, args.output)
