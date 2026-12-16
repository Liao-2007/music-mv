"""Check the portfolio paths in the index. Run in a clean checkout or after staging."""

from pathlib import Path
from urllib.parse import unquote, urlsplit
import os
import re
import subprocess

ROOT = Path(__file__).resolve().parents[1]
os.chdir(ROOT)


def git(*args):
    return subprocess.check_output(["git", *args])


files = {Path(os.fsdecode(p)) for p in git("ls-files", "-z").split(b"\0") if p}
directories = {d for path in files for d in path.parents}
problems = []
links = images = docs = 0
largest = (0, "")
blocked = set(
    "mp3 mp4 m4v m4a mka wav flac opus m3u8 aac alac webm avi ts mov ogg wma mkv 7z rar zip pem key pfx npy pth onnx raw yuv tar gz exe".split()
)
unsafe_dirs = set(
    "private input cache build fx plates output outputs .venv .ssh __pycache__ dist".split()
)
private = re.compile(
    r"(?:github_pat_|gh[pousr]_)[A-Za-z0-9_]{20,}|-----BEGIN [A-Z ]*PRIVATE KEY-----"
    r"|https?://[^\s/]+@|[\w+.-]+@[\w.-]+\.[a-zA-Z]{2,}"
    r"|--preview[.]chatgpt[.]site|sediment[:]/|sandbox[:]/|/work[s]pace/|/h[o]me/[^/$ ]+/"
    r"|(?:secret|password|api_key)\s*[:=]\s*['\"][^'\"]{8,}",
    re.I,
)


def check_link(path, raw):
    global links
    u = urlsplit(raw)
    if u.scheme in {"http", "https"}:
        return
    links += 1
    dest = Path(os.path.normpath(path.parent / unquote(u.path))) if u.path else path
    if dest not in files and dest not in directories:
        problems.append(f"{path}: missing {raw}")
    elif u.fragment:
        anchor = unquote(u.fragment)
        m = re.fullmatch(r"L([0-9]+)(?:-L([0-9]+))?", anchor)
        if dest not in files:
            problems.append(f"{path}: invalid target {raw}")
            return
        body = dest.read_text(encoding="utf-8")
        if m:
            if not 1 <= int(m[1]) <= int(m[2] or m[1]) <= len(body.splitlines()):
                problems.append(f"{path}: invalid line {raw}")
        else:
            ids = {
                re.sub(r"[^\w -]", "", t.lower()).replace(" ", "-")
                for t in re.findall(r"^#+ (.+)", body, re.M)
            }
            if anchor not in ids:
                problems.append(f"{path}: unknown anchor {raw}")


for path in sorted(files):
    if path.is_symlink() or not path.is_file():
        problems.append(f"Missing or linked file: {path}")
        continue
    size = path.stat().st_size
    largest = max(largest, (size, str(path)))
    suffixes = {s.lower()[1:] for s in path.suffixes}
    if (
        size > 10 * 1024 * 1024
        or suffixes & blocked
        or set(path.parts) & unsafe_dirs
        or path.name.startswith(".env")
        or re.search(r"[.]\d{3,}$", path.name)
    ):
        problems.append(f"Review before publishing: {path}")
    data = path.read_bytes()
    if path.suffix.lower() in {".jpg", ".png"}:
        from PIL import Image

        with Image.open(path) as image:
            image.load()
            if image.format not in {"JPEG", "PNG"} or image.getexif():
                problems.append(f"Unexpected format or EXIF: {path}")
            if path.name == "cover.jpg" and image.width < 1920:
                problems.append(f"Cover below HD: {path}")
        images += 1
        continue
    if (
        data.startswith((b"PK\x03\x04", b"ID3", b"fLaC", b"OggS"))
        or data[4:8] == b"ftyp"
        or b"\x00" in data
    ):
        problems.append(f"Unexpected binary: {path}")
        continue
    text = data.decode("utf-8")
    if private.search(text):
        problems.append(f"Review possible private data: {path}")
    if path.suffix == ".md":
        docs += 1
        body = re.sub(r"^```.*?^```", "", text, flags=re.S | re.M)
        for href in re.findall(r'\]\(([^)]+)\)|(?:src|href)="([^"]+)"', body):
            check_link(path, href[0] or href[1])
if subprocess.run(["git", "diff", "--quiet"]).returncode:
    problems.append("Unstaged tracked changes detected")
print(f"{len(files)} files, {docs} Markdown, {links} local references, {images} images")
print("Largest file:", largest)
if problems:
    raise SystemExit("\n".join(problems))
