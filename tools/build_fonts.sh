#!/usr/bin/env bash
# Regenerates every bitmap font header used by the panel.
# Run from the project root:  bash tools/build_fonts.sh
set -euo pipefail
OUT=components/panel_ui/include/fonts
F=assets/fonts
mkdir -p "$OUT"

# Body text. Native grid is 16px (7px capitals). '`' is swapped for the degree sign.
python3 tools/ttf2gfx.py $F/Coders_Crux.ttf --size 16 --name CodersCrux16 \
  --out $OUT/CodersCrux16.h --remap '`=0xB0' \
  --credit "Coder's Crux by NAL, CC BY 3.0 (creativecommons.org/licenses/by/3.0)"

# Big numbers / headings. Native grid is 25px. Draw it at setTextSize(2) for the big temperature.
python3 tools/ttf2gfx.py $F/Nightmare_Codehack.otf --size 25 --name NightmareCodehack25 \
  --out $OUT/NightmareCodehack25.h --remap '`=0xB0' \
  --credit "Nightmare Codehack by Chequered Ink, free for personal non-commercial use (chequered.ink/font-license)"

# Section labels. Native grid is 16px; capitals render as boxed tiles.
python3 tools/ttf2gfx.py $F/Cubixcode.ttf --size 16 --name Cubixcode16 \
  --out $OUT/Cubixcode16.h \
  --credit "Cubixcode by LeoXLeoxxxxx, 100% free (dafont.com/cubixcode.font)"

# Symbols. Native grid is 16px. Only A-Z are needed (a-z are the same pictures).
python3 tools/ttf2gfx.py $F/minedings.ttf --size 16 --name MineDings16 \
  --out $OUT/MineDings16.h --first 0x41 --last 0x5A \
  --credit "MineDings by The Dab Master, CC BY-NC-SA 3.0 (creativecommons.org/licenses/by-nc-sa/3.0)"
