"""Fetch a checksum-pinned OFL font for the title card."""

from pathlib import Path
from hashlib import sha256
from urllib.request import urlopen

output = Path(__file__).resolve().parents[1] / "brush.ttf"
url = "https://raw.githubusercontent.com/google/fonts/main/ofl/mashanzheng/MaShanZheng-Regular.ttf"
expected = "6d2546bb189c732a8ca29af9e22457b152387d158aa459e4ac2ce1e51788b7fb"
data = output.read_bytes() if output.exists() else urlopen(url, timeout=60).read()
if sha256(data).hexdigest() != expected:
    raise SystemExit("Unexpected font hash. Check brush.ttf or the upstream revision.")
if not output.exists():
    output.write_bytes(data)
