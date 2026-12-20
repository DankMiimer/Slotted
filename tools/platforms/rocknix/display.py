"""Own only Slotted's Sway window rules; retain regenerated ROCKNIX emulator rules."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import subprocess
import time

ROOT=Path('/storage/.config/slotted')
CONFIG=Path('/storage/.config/sway/config')
FRAGMENT=ROOT/'sway-portrait.conf'
INCLUDE='include '+str(FRAGMENT)
DISABLED='# slotted-disabled: '
PROFILE='''# Slotted RGDS: one portrait texture over the two equal panels.
output DSI-2 pos 0 0
output DSI-1 pos 640 0
output DSI-1 power on
for_window [app_id="emulationstation"] floating enable, fullscreen disable, border none, move window to output DSI-2, resize set 1280 px 480 px, move absolute position 0 0, focus, output DSI-1 power on
'''
PLACE='[app_id="emulationstation"] floating enable, fullscreen disable, border none, move window to output DSI-2, resize set 1280 px 480 px, move absolute position 0 0, focus'


def ipc(command):
    return subprocess.check_output(['swaymsg',command],text=True)


def config_text(before,enable):
    lines=[s[len(DISABLED):] if s.startswith(DISABLED) else s for s in before.splitlines() if s.strip()!=INCLUDE]
    if enable:
        for i,line in enumerate(lines):
            text=line.lstrip()
            if '[app_id="emulationstation"]' in text and (
                text.startswith('for_window') or
                text.startswith('exec_always') and any(word in text for word in ('power off',' focus',' move',' resize'))):
                lines[i]=DISABLED+line
        lines.append(INCLUDE)
    return '\n'.join(lines)+'\n'


def configure(enable):
    os.environ.update(XDG_RUNTIME_DIR='/var/run/0-runtime-dir',WAYLAND_DISPLAY='wayland-1',
                      SWAYSOCK='/var/run/0-runtime-dir/sway-ipc.0.sock')
    for _ in range(100):
        try:
            panels=json.loads(subprocess.check_output(['swaymsg','-t','get_outputs'],stderr=subprocess.DEVNULL));break
        except (OSError,subprocess.CalledProcessError):time.sleep(.1)
    else:raise RuntimeError('Sway did not become ready')
    if enable:
        outputs={p['name']:p for p in panels}
        if not all(k in outputs and outputs[k]['rect']['width']==640 and outputs[k]['rect']['height']==480 for k in ('DSI-2','DSI-1')):
            raise RuntimeError('The RGDS adapter requires its two 640x480 DSI panels')
    before=CONFIG.read_text()
    # Restore our comments first, so every restart is idempotent and disable
    # preserves any unrelated edits made since activation.
    if enable:
        FRAGMENT.write_text(PROFILE)
    after=config_text(before,enable)
    if after!=before:CONFIG.write_text(after)
    ipc('reload')
    if enable:
        ipc('output DSI-1 power on')
        # Before frontend startup there is intentionally no matching surface.
        # The for_window rule places it when SDL creates it.
        subprocess.run(['swaymsg',PLACE],capture_output=True,check=False)
    receipt=dict(enabled=enable,config=str(CONFIG),fragment=str(FRAGMENT),
                 configSha256=hashlib.sha256(after.encode()).hexdigest())
    (ROOT/'display.json').write_text(json.dumps(receipt,indent=2)+'\n')
    return receipt


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('action',choices=('enable','disable'))
    print(json.dumps(configure(p.parse_args().action=='enable')))
