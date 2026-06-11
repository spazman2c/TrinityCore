#!/usr/bin/env python3
from __future__ import annotations

import subprocess
from pathlib import Path

from PIL import Image


REPO_ROOT = Path(__file__).resolve().parents[1]
DEFAULT_SOURCE = Path("/Users/chris/Downloads/82f3352a-e3ce-462b-8bf7-e1897757cddf.png")
DEFAULT_STAGE = REPO_ROOT / "downloads" / "disabled-login-media" / "patch-enus-x-stage"


def make_padded_login_background(source: Path, output: Path) -> None:
    """Pack the 16:9 login mockup into a WoW-safe power-of-two texture."""
    image = Image.open(source).convert("RGBA")
    visible = image.resize((1024, 576), Image.Resampling.LANCZOS)
    wallpaper = Image.new("RGBA", (1024, 1024), (0, 0, 0, 255))
    wallpaper.alpha_composite(visible, (0, 0))
    output.parent.mkdir(parents=True, exist_ok=True)
    wallpaper.save(output)


def build_blp(input_png: Path, output_blp: Path, width: int, height: int) -> None:
    subprocess.run(
        [
            "node",
            str(REPO_ROOT / "scripts" / "build-glue-blp.js"),
            str(input_png),
            str(output_blp),
            str(width),
            str(height),
        ],
        cwd=REPO_ROOT,
        check=True,
    )


def main() -> None:
    wallpaper_png = REPO_ROOT / "downloads" / "PrivateServerX_LoginBackgroundPadded.png"
    make_padded_login_background(DEFAULT_SOURCE, wallpaper_png)

    build_blp(
        wallpaper_png,
        DEFAULT_STAGE / "Interface" / "Glues" / "PrivateServerX" / "LoginBackground.blp",
        1024,
        1024,
    )
    print(f"Wrote padded login background {wallpaper_png}")


if __name__ == "__main__":
    main()
