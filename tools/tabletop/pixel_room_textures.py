"""Smaller "pixel" variants of the prepared room textures (TVs and tables).

The user's request (30 Oct 2026): try smaller room textures; a pixel-art look is fine as
long as the room keeps its cozy gaming-basement feel. At the 720x480 panel the 4096^2
maps are mostly minified, and each costs ~0.7 s to decode and ~0.25 s to upload on the
RG34XXSP. This writes box-filtered copies (integer reduction, RGB or RGBA kept) of every
texture a room's scene.txt lists, at most SIZE pixels on a side, into OUTPUT/<room>/.
The frontend reads them with SLOT_SCENE_ROOM_TEXTURES=OUTPUT (or "pixel" for an in-theme
<room>/pixel/ folder). The originals are only read.

    python -m tools.tabletop.pixel_room_textures ASSETS/tabletop OUTPUT [--size 1024]
"""
import argparse
import hashlib
import json
from pathlib import Path
from PIL import Image


def scene_textures(folder):
    """Texture names listed by a prepared room's scene.txt (SCTABLETOP1)."""
    words = (folder / 'scene.txt').read_text().split()
    if len(words) < 14 or words[0] != 'SCTABLETOP1':
        return []
    count = int(words[1])
    parts = words[14:14 + 3 * count]
    return sorted({parts[3 * i + 1] for i in range(count) if parts[3 * i + 1] != '-'})


def reduce(source, size):
    image = Image.open(source)
    image.load()
    mode = 'RGBA' if 'A' in image.getbands() else 'RGB'
    image = image.convert(mode)
    factor = 1
    while max(image.size) // (factor * 2) >= size and image.size[0] % (factor * 2) == 0 and image.size[1] % (factor * 2) == 0:
        factor *= 2
    return (image.reduce(factor) if factor > 1 else image), factor


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('tabletop', type=Path)
    parser.add_argument('output', type=Path)
    parser.add_argument('--size', type=int, default=1024)
    args = parser.parse_args()
    if args.output.exists():
        raise SystemExit('Output exists; choose a fresh folder: ' + str(args.output))
    manifest = {'size': args.size, 'rooms': {}}
    for folder in sorted(p for p in args.tabletop.iterdir() if (p / 'scene.txt').is_file()):
        for name in scene_textures(folder):
            source = folder / name
            if not source.is_file():
                continue
            image, factor = reduce(source, args.size)
            if factor == 1:
                continue  # already small enough: the frontend keeps the original
            target = args.output / folder.name / name
            target.parent.mkdir(parents=True, exist_ok=True)
            image.save(target, format='PNG')
            manifest['rooms'].setdefault(folder.name, {})[name] = {
                'source': hashlib.sha256(source.read_bytes()).hexdigest(),
                'sourceSize': list(Image.open(source).size), 'size': list(image.size), 'mode': image.mode,
                'sha256': hashlib.sha256(target.read_bytes()).hexdigest(), 'bytes': target.stat().st_size}
    (args.output / 'manifest.json').write_text(json.dumps(manifest, indent=2) + '\n')
    for room, files in manifest['rooms'].items():
        for name, item in files.items():
            print(room + '/' + name, item['sourceSize'], '->', item['size'], item['mode'], item['bytes'])


if __name__ == '__main__':
    main()
