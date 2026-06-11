#!/usr/bin/env python3
from __future__ import annotations

import argparse
import struct
from pathlib import Path

from PIL import Image, ImageFilter


DEFAULT_SOURCE = Path("/Users/chris/Downloads/82f3352a-e3ce-462b-8bf7-e1897757cddf.png")
DEFAULT_STAGE = Path(__file__).resolve().parents[1] / "downloads" / "patch-enus-x-stage"
LOADING_SCREEN_FILES = (
    "LoadScreenRagefireChasm.blp",
    "LoadScreenDungeon.blp",
)


def cover_resize(image: Image.Image, size: tuple[int, int]) -> Image.Image:
    src_w, src_h = image.size
    dst_w, dst_h = size
    scale = max(dst_w / src_w, dst_h / src_h)
    new_size = (round(src_w * scale), round(src_h * scale))
    resized = image.resize(new_size, Image.Resampling.LANCZOS)
    left = (resized.width - dst_w) // 2
    top = (resized.height - dst_h) // 2
    return resized.crop((left, top, left + dst_w, top + dst_h))


def contain_resize(image: Image.Image, max_size: tuple[int, int]) -> Image.Image:
    copy = image.copy()
    copy.thumbnail(max_size, Image.Resampling.LANCZOS)
    return copy


def build_square_loading_screen(source: Path, size: int) -> Image.Image:
    image = Image.open(source).convert("RGB")

    background = cover_resize(image, (size, size))
    background = background.filter(ImageFilter.GaussianBlur(radius=12))
    darkener = Image.new("RGB", (size, size), (0, 0, 0))
    background = Image.blend(background, darkener, 0.28)

    foreground = contain_resize(image, (size, int(size * 0.72)))
    x = (size - foreground.width) // 2
    y = (size - foreground.height) // 2
    background.paste(foreground, (x, y))
    return background


def assert_blp2_dxt_size(path: Path, size: tuple[int, int]) -> None:
    data = path.read_bytes()[:20]
    if len(data) < 20 or data[:4] != b"BLP2":
        raise SystemExit(f"{path} is not a BLP2 file")

    encoding = data[8]
    width, height = struct.unpack_from("<II", data, 12)
    if encoding != 2 or (width, height) != size:
        raise SystemExit(f"{path} has invalid BLP header encoding={encoding} size={(width, height)}")


def save_blp(image: Image.Image, out: Path) -> None:
    # WoW 3.3.5 loading screens are safest as DXT-compressed BLP2. Pillow writes
    # paletted BLP2 files, which can render as a flat green screen in the client.
    import subprocess
    import tempfile

    out.parent.mkdir(parents=True, exist_ok=True)
    repo_root = Path(__file__).resolve().parents[1]
    builder = repo_root / "scripts" / "build-glue-blp.js"

    with tempfile.NamedTemporaryFile(suffix=".png") as temp:
        image.convert("RGBA").save(temp.name)
        subprocess.run(
            ["node", str(builder), temp.name, str(out), str(image.width), str(image.height)],
            cwd=repo_root,
            check=True,
        )

    assert_blp2_dxt_size(out, image.size)


def main() -> None:
    parser = argparse.ArgumentParser(description="Build Private Server X loading screen BLP assets.")
    parser.add_argument("--source", type=Path, default=DEFAULT_SOURCE)
    parser.add_argument("--stage", type=Path, default=DEFAULT_STAGE)
    parser.add_argument("--width", type=int, default=1024)
    parser.add_argument("--height", type=int, default=512)
    args = parser.parse_args()

    if not args.source.is_file():
        raise SystemExit(f"Missing source image: {args.source}")

    out_dir = args.stage / "Interface" / "Glues" / "LoadingScreens"
    out_dir.mkdir(parents=True, exist_ok=True)

    loading = cover_resize(Image.open(args.source).convert("RGB"), (args.width, args.height))
    preview = args.stage.parent / "PrivateServerX_LoadScreenPreview.png"
    loading.save(preview)

    for filename in LOADING_SCREEN_FILES:
        out = out_dir / filename
        save_blp(loading, out)
        print(f"Wrote {out}")

    print(f"Wrote preview {preview}")


if __name__ == "__main__":
    main()
