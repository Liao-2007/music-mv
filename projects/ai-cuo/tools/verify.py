"""Verify the archived package or one user's local copy of a released file."""

from argparse import ArgumentParser
from hashlib import file_digest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
RESULTS = ROOT / "docs/results"


def sha256(path):
    with path.open("rb") as stream:
        return file_digest(stream, "sha256").hexdigest()


def verify(path, expected):
    actual = sha256(path)
    if actual != expected:
        raise ValueError(f"SHA-256 mismatch: {path.name} ({actual})")


def records(path):
    for line in path.read_text("utf-8").splitlines():
        digest, name = line.split("  ", 1)
        yield name, digest


def check_project():
    checked = set()
    for manifest in [
        ROOT / "ART-SHA256.txt",
        RESULTS / "production.sha256",
        RESULTS / "previews.sha256",
    ]:
        for name, digest in records(manifest):
            target = ROOT / name
            if (
                name in checked
                or target.is_symlink()
                or not target.resolve().is_relative_to(ROOT)
            ):
                raise ValueError(f"Unexpected entry: {name}")
            verify(target, digest)
            checked.add(name)
    art = {p.relative_to(ROOT).as_posix() for p in (ROOT / "art").glob("*.png")}
    frames = {
        p.relative_to(ROOT).as_posix() for p in (ROOT / "docs/frames").glob("*.jpg")
    }
    if len(art) != 32 or len(frames) != 64 or not (art | frames) <= checked:
        raise ValueError("Incomplete artwork or storyboard")
    print(f"{len(checked)} production and image files OK")


if __name__ == "__main__":
    cli = ArgumentParser(description=__doc__)
    cli.add_argument("--release", choices=["1440p", "720p"])
    cli.add_argument("file", type=Path, nargs="?")
    args = cli.parse_args()
    try:
        if args.release and args.file:
            verify(args.file, dict(records(RESULTS / "release.sha256"))[args.release])
            print(f"Verified {args.release}")
        elif args.file:
            print(sha256(args.file))
        elif args.release:
            cli.error("Provide a file for --release")
        else:
            check_project()
    except (ValueError, OSError) as issue:
        raise SystemExit(str(issue))
