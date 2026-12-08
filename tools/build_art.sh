#!/usr/bin/env bash
# Regenerates the icon and ghost headers from the PNG files in assets/art/.
# Run from the project root:  bash tools/build_art.sh
set -euo pipefail
python3 tools/make_icons.py
python3 tools/img2bitmap.py assets/art/icons/*.png --prefix icon_ --out components/panel_ui/include/icons.h
python3 tools/img2bitmap.py assets/art/Ghostyyy_Weather.png --out components/panel_ui/include/ghost.h
