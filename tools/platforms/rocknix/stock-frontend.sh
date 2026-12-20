#!/bin/bash
# Switch back without removing Slotted, its models or private settings (MIT).
set -eu
systemctl stop essway.service
python3 /storage/.config/slotted/runtime/display.py disable
conf=/storage/.config/system.d/essway.service.d/slotted.conf
if [ -e "$conf" ]; then mv "$conf" "$conf.disabled"; fi
systemctl daemon-reload
systemctl start essway.service
