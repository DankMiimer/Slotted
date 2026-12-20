#!/bin/bash
# Slotted's private ROCKNIX frontend adapter (MIT).
. /usr/bin/es_settings
set -eu
export SLOT_PLATFORM=rocknix
export SLOT_DISPLAY_PROFILE=dual-horizontal
export SLOT_TABLETOP_ASSETS=/storage/.config/emulationstation/themes/Slotted/_slot/tabletop-rgds
export SLOT_SCENE_CORE_LIMIT=13
export SLOT_SCENE_PREWARM=all
if [ -d /storage/.config/slotted/shelf-labels ]; then
    export SLOT_SHELF_LABELS=/storage/.config/slotted/shelf-labels
fi
export SDL_VIDEODRIVER=wayland
export XDG_RUNTIME_DIR=/var/run/0-runtime-dir
export WAYLAND_DISPLAY=wayland-1
export SWAYSOCK=/var/run/0-runtime-dir/sway-ipc.0.sock
python3 /storage/.config/slotted/runtime/display.py enable
mkdir -p /tmp/slotted
# Evidence stays on RAM, as SD-card log writes previously caused visible stalls.
if [ -e /storage/.config/slotted/diagnostics ]; then
    export SLOT_SCENE_ROOMLOG=/tmp/slotted/room.tsv
    export SLOT_SCENE_STREAMLOG=/tmp/slotted/stream.tsv
fi
exec /storage/.config/slotted/runtime/emulationstation --no-splash --resolution 1280 480
