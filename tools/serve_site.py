#!/usr/bin/env python3
"""Serve the folder this file is in on this computer only: the simulator, and the installer at /install/.

Unlike `python3 -m http.server`, it tells the browser to keep nothing, so a new download is never mixed up with the
firmware of an older one. tools/export_site.py puts it into site/ as serve.py."""
import sys
from functools import partial
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

PORT = int(sys.argv[1]) if len(sys.argv) > 1 else 8821


class Fresh(SimpleHTTPRequestHandler):
    extensions_map = {**SimpleHTTPRequestHandler.extensions_map, ".js": "text/javascript", ".wasm": "application/wasm"}

    def end_headers(self):
        self.send_header("Cache-Control", "no-store")
        super().end_headers()

    def log_message(self, *args):
        pass


if __name__ == "__main__":
    here = str(Path(__file__).resolve().parent)
    try:
        server = ThreadingHTTPServer(("127.0.0.1", PORT), partial(Fresh, directory=here))
    except OSError:
        sys.exit(f"Port {PORT} is in use, maybe by an older download: stop that one, or run  python3 serve.py {PORT + 1}")
    print(f"Open this in Chrome or Edge:  http://localhost:{PORT}/install/\n(the simulator: http://localhost:{PORT}/)  Ctrl+C stops it.", flush=True)
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        pass
