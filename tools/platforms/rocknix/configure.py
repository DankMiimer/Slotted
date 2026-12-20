"""Create private Slotted settings on ROCKNIX; never modify stock settings or saves."""
import json
from pathlib import Path
import shutil
import xml.etree.ElementTree as ET

ROOT=Path('/storage/.config/slotted')


def configure():
    frontend=ROOT/'frontend';frontend.mkdir(parents=True,exist_ok=True)
    settings=frontend/'es_settings.cfg'
    if not settings.exists():
        tree=ET.parse('/storage/.config/emulationstation/es_settings.cfg')
        root=tree.getroot()
        values={
            'ThemeSet':('string','Slotted'),
            'StartupSystem':('string',''),
            'SlottedHomeConsole':('string','gba'),
            'SlottedHomeFocus':('string','console'),
            'subset.slot-tv-model':('string','panasonic'),
            'subset.slotted-motion':('string','full'),
            'subset.slotted-crt':('string','on'),
            'SaveGamelistsOnExit':('bool','true'),
            'ShowExit':('bool','true'),
            'ScrapeRatings':('bool','false'),
            'BackgroundMusic':('bool','false'),
            'UIMode':('string','Full'),
            'InvertButtons':('bool','true'),
        }
        for name,(kind,value) in values.items():
            for node in list(root):
                if node.get('name')==name:root.remove(node)
            ET.SubElement(root,kind,name=name,value=value)
        tree.write(settings,encoding='utf-8',xml_declaration=True)
    for name in ('es_input.cfg','es_systems.cfg'):
        dest=frontend/name
        if not dest.exists():
            source=Path('/storage/.config/emulationstation')/name
            if not source.is_file():source=Path('/usr/config/emulationstation')/name
            shutil.copy2(source,dest)
    dest=frontend/'system.cfg'
    if not dest.exists():
        lines=Path('/storage/.config/system/configs/system.cfg').read_text().splitlines()
        # The stock profile owns its bootgame and its legacy theme activation.
        dest.write_text('\n'.join(line for line in lines if not line.startswith('global.bootgame.'))+'\n')
    dropin=Path('/storage/.config/system.d/essway.service.d/slotted.conf')
    dropin.parent.mkdir(parents=True,exist_ok=True)
    dropin.write_text('[Service]\nExecStart=\nExecStart=/storage/.config/slotted/runtime/start-slotted.sh\n')
    print(json.dumps(dict(state='configured-not-started',settings=str(settings),serviceDropin=str(dropin))))


if __name__=='__main__':configure()
