"""Bake offline shelf labels from ROCKNIX game titles using Slotted's own shells."""
import argparse
from functools import lru_cache
import json
from pathlib import Path, PurePosixPath
import re
import sys
from types import SimpleNamespace
import xml.etree.ElementTree as ET

MODELS = {'gb':'gb', 'gbc':'gbc', 'gba':'gba', 'nds':'nds', 'nes':'nes',
          'snes':'snes', 'n64':'n64', 'megadrive':'md', 'genesis':'md', 'md':'md'}
ROM_ROOT = Path('/storage/roms')


def scan(config):
    """Read names and gamelists on the handheld. ROM contents are never read."""
    games = {}
    for system in ET.parse(config).getroot().findall('system'):
        model = MODELS.get(system.findtext('name'))
        if not model:
            continue
        directory = Path(system.findtext('path', ''))
        if not directory.is_dir() or not directory.resolve().is_relative_to(ROM_ROOT):
            continue
        extensions = set(system.findtext('extension', '').lower().split())
        gamelist = directory / 'gamelist.xml'
        titles = {}
        if gamelist.is_file():
            for entry in ET.parse(gamelist).getroot().findall('game'):
                path = entry.findtext('path')
                title = entry.findtext('name')
                if path and title:
                    titles[directory / path] = title
        for game in sorted(directory.rglob('*')):
            relative = game.relative_to(ROM_ROOT)
            if game.suffix.lower() not in extensions or any(part.startswith('.') for part in relative.parts):
                continue
            if game.is_file() and game.resolve().is_relative_to(ROM_ROOT):
                title = titles.get(game, re.sub(r'\s*\([^)]*\)|\s*\[[^\]]*\]', '', game.stem).strip() or game.stem)
                games[relative.as_posix()] = {'title':title, 'model':model}
    return games


def bake(inventory, output, assets):
    # This is a host-side bake. ROCKNIX only needs to read the finished PNGs.
    sys.path.insert(0, str(assets))
    from slotcart import labels, render, shells

    @lru_cache(maxsize=None)
    def shape(name):
        return render.Shape(assets / 'shapes' / name)

    count = 0
    for name, game in sorted(inventory.items()):
        relative = PurePosixPath(name)
        model = game['model']
        if relative.is_absolute() or '..' in relative.parts or model not in MODELS.values():
            raise ValueError('Invalid game entry: ' + name)
        region = relative.stem.upper()
        if model == 'snes' and ('(USA' in region or '(CANADA' in region):
            model = 'snes-us'
        if model == 'md' and 'JAPAN' in region and not any(key in region for key in ('USA', 'EUROPE')):
            model = 'md-jp'
        title = game['title']
        material = shells.default_shell(shells.Header(game['model'], '', '', 0xC0 if model == 'gbc' else 0))
        palette = labels.paper_colour(SimpleNamespace(title=title))
        destination = output / (relative.as_posix() + '.png')
        destination.parent.mkdir(parents=True, exist_ok=True)
        for outline, target in [(model, destination)] + (
                [('snes-tzakol', destination.with_suffix('.tzakol.png'))] if game['model'] == 'snes' else []):
            cart = shape(outline)
            label = labels.text_label(cart.well_size, title, palette)
            pixels = render.face(cart, material, label)
            pixels.save(target, 'PNG', optimize=True)
            count += 1
    return count


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest='action', required=True)
    discover = commands.add_parser('scan')
    discover.add_argument('systems', type=Path)
    build = commands.add_parser('bake')
    build.add_argument('inventory', type=Path)
    build.add_argument('output', type=Path)
    build.add_argument('--assets', type=Path)
    args = parser.parse_args()
    if args.action == 'scan':
        print(json.dumps(scan(args.systems), ensure_ascii=True))
    else:
        assets = args.assets or Path(__file__).resolve().parents[3] / 'theme/art-book-slot/_slot'
        print(bake(json.loads(args.inventory.read_text(encoding='utf-8-sig')), args.output, assets))


if __name__ == '__main__':
    main()
