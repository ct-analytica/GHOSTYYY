#!/usr/bin/env bash
# Preview the panel on your computer, no board needed.
#
#   bash tools/sim.sh            -> sim_out/screen.png   (normal weather)
#   bash tools/sim.sh offline    -> sim_out/screen-offline.png
#
# Needs: a C compiler (gcc or clang) and Python 3 with Pillow.
set -euo pipefail
cd "$(dirname "$0")/.."

SCENARIO="${1:-normal}"
CC="${CC:-gcc}"
UI=components/panel_ui
mkdir -p sim_out
"$CC" -std=c11 -O1 -Wall -Wextra -I"$UI/include" \
  sim/sim_main.c "$UI"/*.c -lm -o sim_out/panel_sim

NAME=screen
[ "$SCENARIO" != "normal" ] && NAME="screen-$SCENARIO"
./sim_out/panel_sim "sim_out/$NAME.pbm" "$SCENARIO"

# Blow it up 3x with hard pixel edges so you can see every dot.
python3 - "$NAME" <<'EOF'
import sys
from PIL import Image
name = sys.argv[1]
img = Image.open(f"sim_out/{name}.pbm").convert("L")
img.resize((600, 600), Image.NEAREST).save(f"sim_out/{name}.png")
print(f"preview: sim_out/{name}.png")
EOF
