#!/usr/bin/env python3
"""Serve one web build from memory on the loopback interface."""

import argparse
import mimetypes
import os
from http import HTTPStatus
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from urllib.parse import unquote, urlsplit

PROJECT_DIR = Path(__file__).resolve().parents[1]
INSTALL_DIR = PROJECT_DIR / "app" / "web" / "install"
UPDATER_FILES = ("fm1ota.js", "fm1pkg.js", "fm1ports.js")
PAGE = "text/html; charset=utf-8"
SCRIPT = "text/javascript; charset=utf-8"

# fm1-base's simulator page, with this firmware's name and what to try in place of the English screen reader
GUIDE = """<p class="to-install"><a href="install/">Install it on an FM-1</a></p>
<section class="help" aria-label="What to try">
  <div><h2>Play</h2><p>Press the keys: the creature on the screen sings the note, bashed or tapped. PLAY sings a whole song; the keys light up as it goes.</p></div>
  <div><h2>Choose</h2><p>PRESETS turns through nine boxes: animals, dinosaurs, vehicles, instruments, drums, sea, space, monsters, Basel Fasnacht. ALGORITHM turns through the creatures in a box, and a voice says each name in Mandarin. SELECT picks the song.</p></div>
  <div><h2>Discover</h2><p>The four small knobs: weather, friends who sing along, silliness, echo. Every other button is a toy sound. While a song plays, hold FX, SEL, ENV, LFO, EDIT, SAVE or SEQ to tear it up. Hold REC for a copy-me game; hold SEQ to hear your own tune again.</p></div>
</section>
"""
EDITS = (
    ("<title>wanjufang in the browser</title>",
     '<title>玩具房 Toy Room simulator</title>\n<meta name="claude:search" content="A playable FM-1 pocket synthesiser running the '
     "Wanjufang (Toy Room) firmware: click its keys, knobs and buttons to make paper cut-out animals and dinosaurs sing and to hear "
     'their names in Mandarin Chinese. A browser simulator of the real firmware, drawn as the device\'s front panel.">'),
    ("<h1>wanjufang</h1>", "<h1>玩具房 Toy Room</h1>\n  <p>The same code the FM-1 runs</p>"),
    ("wanjufang uses", "The toy uses"),
    ("../fonts/fonts.css", "fonts/fonts.css"),
    ("</style>", "#speak { display: none; }\n</style>"),
    ("</main>", GUIDE + "</main>"),
)


def simulator_page(page):
    for old, new in EDITS:
        if old not in page:
            raise ValueError(f"fm1-base's simulator page has changed: no {old!r}")
        page = page.replace(old, new, 1)
    return page


def load_assets(build):
    """the site: the simulator at /, the installer at /install/ and the firmware it installs"""
    emu = build / "emu"
    for name in ("index.html", "app.wasm", "worklet.js"):
        if not (emu / name).is_file():
            raise FileNotFoundError(f"Missing {emu / name}. Run ./build.sh --web first.")
    assets = {"/index.html": (PAGE, simulator_page((emu / "index.html").read_text()).encode()),
              "/app.wasm": ("application/wasm", (emu / "app.wasm").read_bytes())}
    for path in sorted(emu.glob("*.js")):
        assets[f"/{path.name}"] = (SCRIPT, path.read_bytes())
    for path in sorted((build / "fonts").rglob("*")):
        if path.is_file():
            kind = mimetypes.guess_type(path.name)[0] or "application/octet-stream"
            assets["/" + path.relative_to(build).as_posix()] = (kind, path.read_bytes())

    assets["/install/index.html"] = (PAGE, (INSTALL_DIR / "index.html").read_bytes())
    assets["/install/installer.js"] = (SCRIPT, (INSTALL_DIR / "installer.js").read_bytes())
    platform = PROJECT_DIR / os.environ.get("FM1_BASE_DIR", ".deps/fm1-base")
    for name in UPDATER_FILES:
        assets[f"/install/{name}"] = (SCRIPT, (platform / "web" / name).read_bytes())
    package = build / "wanjufang.fwsc"
    if package.is_file():
        assets["/firmware/wanjufang.fwsc"] = ("application/octet-stream", package.read_bytes())
    return assets


def serve(assets, port):
    class PreviewHandler(BaseHTTPRequestHandler):
        def do_HEAD(self):
            self.serve_asset(send_body=False)

        def do_GET(self):
            self.serve_asset(send_body=True)

        def serve_asset(self, send_body):
            path = unquote(urlsplit(self.path).path)
            if path == "/install":
                self.send_response(HTTPStatus.TEMPORARY_REDIRECT)
                self.send_header("Location", "/install/")
                self.end_headers()
                return

            entry = assets.get(path + "index.html" if path.endswith("/") else path)
            if entry is None:
                self.send_error(HTTPStatus.NOT_FOUND)
                return

            content_type, body = entry
            self.send_response(HTTPStatus.OK)
            self.send_header("Content-Type", content_type)
            self.send_header("Content-Length", str(len(body)))
            self.send_header("Cache-Control", "no-store")
            self.end_headers()
            if send_body:
                self.wfile.write(body)

    with ThreadingHTTPServer(("127.0.0.1", port), PreviewHandler) as server:
        print(f"Wanjufang is ready at http://127.0.0.1:{server.server_port}/", flush=True)
        server.serve_forever()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build", type=Path, default=PROJECT_DIR / "app" / "build")
    parser.add_argument("--port", type=int, default=8820)
    args = parser.parse_args()
    try:
        serve(load_assets(args.build), args.port)
    except KeyboardInterrupt:
        pass
    except OSError as error:
        parser.exit(1, f"{error}\n")


if __name__ == "__main__":
    main()
