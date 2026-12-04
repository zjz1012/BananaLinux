#!/bin/bash
# PortMaster: installs and runs ports (portmaster.games)
#
# BananaOS: on this network github.com answers 20.6.7.17 (DNS poisoning) and every request times out;
# PortMaster's harbourmaster only catches ConnectionError, so one ReadTimeout killed the whole menu
# (splash, then straight back to the shelf). /data/portmaster-fix hooks requests: github.com goes
# through a mirror, and any request error comes back as ConnectionError, which the code handles.
#   /data/portmaster-fix/mirror.conf   mirrors, one per line, tried in order
#   /data/portmaster-fix/mirror.log    what was fetched through which mirror, and what failed
# Delete that folder and this export to go back to stock behaviour.
export PYTHONPATH=/data/portmaster-fix${PYTHONPATH:+:$PYTHONPATH}
exec bash /roms/ports/PortMaster/PortMaster.sh
