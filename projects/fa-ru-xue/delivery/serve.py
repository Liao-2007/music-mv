import argparse
import hashlib
import json
import re
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from urllib.parse import urlsplit

base = Path(__file__).resolve().parent

parser = argparse.ArgumentParser(description="Serve a local, prepared download page over loopback.")
parser.add_argument("film", type=Path)
parser.add_argument("folder", type=Path)
parser.add_argument("--port", type=int, default=8090)
args = parser.parse_args()
out = args.folder
film = args.film
blocksize = 2000000
metadata = json.loads((out / "blocks.json").read_text())
with film.open("rb") as f:
    for length, digest in metadata:
        if hashlib.sha256(f.read(length)).hexdigest() != digest:
            raise SystemExit("Wrong input or corrupted block")
    if f.read(1):
        raise SystemExit("Input has trailing data")
resources = {
    "/": (out / "index.html", "text/html; charset=utf-8"),
    "/cover.jpg": (base.parent / "docs/images/snow0.jpg", "image/jpeg"),
    "/blocks.json": (out / "blocks.json", "application/json"),
}
deliveries = {
    "/original": (film, "FaRuXue-4K.mp4", "video/mp4"),
    "/merge": (out / "Merge-FaRuXue-4K.zip", "Merge-FaRuXue-4K.zip", "application/zip"),
    "/checksum": (out / "FaRuXue-4K-SHA256.txt", "FaRuXue-4K-SHA256.txt", "text/plain"),
}
for i in range(1, 1 + len(list(out.glob("FaRuXue-Part-*.zip")))):
    p = out / f"FaRuXue-Part-{i:02}.zip"
    deliveries[f"/zip/{i}"] = (p, p.name, "application/zip")


class Get(BaseHTTPRequestHandler):
    def do_HEAD(self):
        self.do_GET()

    def do_GET(self):
        try:
            self.reply()
        except (BrokenPipeError, ConnectionResetError, TimeoutError):
            pass

    def log_message(self, *args):
        pass

    def reply(self):
        endpoint = urlsplit(self.path).path
        offset = 0
        status = 200
        fn = None
        if endpoint in resources:
            p, mime = resources[endpoint]
            length = p.stat().st_size
        elif endpoint in deliveries:
            p, fn, mime = deliveries[endpoint]
            length = p.stat().st_size
            request = self.headers.get("Range")
            if request:
                m = re.fullmatch(r"bytes=(\d+)-(\d*)", request)
                if not m:
                    return self.send_error(416)
                offset = int(m[1])
                end = min(length - 1, int(m[2]) if m[2] else length - 1)
                if offset > end:
                    return self.send_error(416)
                total = length
                length = end + 1 - offset
                status = 206
        elif match := re.fullmatch(r"/chunk/(\d{1,5})", endpoint):
            i = int(match[1])
            if i >= len(metadata):
                return self.send_error(404)
            p, mime = film, "application/octet-stream"
            offset = i * blocksize
            length = metadata[i][0]
        else:
            return self.send_error(404)
        self.send_response(status)
        self.send_header("Content-Type", mime)
        self.send_header("Content-Length", str(length))
        self.send_header("Cache-Control", "no-store, private, no-transform")
        self.send_header("X-Content-Type-Options", "nosniff")
        self.send_header("Referrer-Policy", "no-referrer")
        if fn:
            self.send_header("Content-Disposition", f'attachment; filename="{fn}"')
            self.send_header("Accept-Ranges", "bytes")
            if status == 206:
                self.send_header("Content-Range", f"bytes {offset}-{end}/{total}")
        self.end_headers()
        if self.command == "HEAD":
            return
        with p.open("rb") as fd:
            fd.seek(offset)
            while length:
                block = fd.read(min(length, 256 * 1024))
                if not block:
                    break
                self.wfile.write(block)
                length -= len(block)


if __name__ == "__main__":
    ThreadingHTTPServer(("127.0.0.1", args.port), Get).serve_forever()
