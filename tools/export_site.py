#!/usr/bin/env python3
"""Write the simulator, the Install on FM-1 page and the device package as a static site in site/.

Any static host can serve site/ as it is: run this after ./build.sh and ./build.sh --web (CI does, and keeps it
with the build). The pages are the same ones tools/preview.py serves locally."""
import json
import shutil
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import preview  # noqa: E402

PROJECT_DIR = Path(__file__).resolve().parents[1]


def main():
    site = PROJECT_DIR / "site"
    assets = preview.load_assets(PROJECT_DIR / "app" / "build")
    if "/firmware/wanjufang.fwsc" not in assets:
        sys.exit("no device package: run ./build.sh first")
    if site.exists():
        shutil.rmtree(site)
    for name, (_, body) in assets.items():
        path = site / name.lstrip("/")
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(body)
    shutil.copy(Path(__file__).with_name("serve_site.py"), site / "serve.py")
    count = sum(1 for p in site.rglob("*") if p.is_file())
    print(f"site     {site.relative_to(PROJECT_DIR)}/  {count} files")


if __name__ == "__main__":
    main()
