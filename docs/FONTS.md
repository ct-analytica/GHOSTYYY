# Fonts: how they were converted, and their licenses

## What's used where

| Font | Role on the panel | Converted at | Shown at |
|---|---|---|---|
| Coder's Crux | Body text: date, time, forecast details | 16 px | 1× (7 px capitals) |
| Nightmare Codehack | Big numbers: temperatures, humidity | 25 px | 2× indoor/outdoor temp, 1× humidity |
| Cubixcode | Section labels: INDOOR, OUTSIDE | 16 px | 2× |
| MineDings | Symbols: the teardrop next to humidity | 16 px | 1× |

## Why those sizes

These are all pixel fonts drawn on a grid. They only look sharp when one grid
square lands on exactly one screen pixel (or 2, 3…). The grid sizes were read
from the font files:

- **Coder's Crux, Cubixcode, MineDings:** the outlines snap to a grid of 1/16
  of the font size, so **16 px** is 1:1.
- **Nightmare Codehack:** grid is 1/25 of the font size, so **25 px** is 1:1.

For bigger text, the code passes `scale = 2` to `gfx_text()`, which doubles each pixel.
That stays sharp and costs no extra flash, unlike converting again at 32 or
50 px.

## Re-running the conversion

```bash
pip install freetype-py
bash tools/build_fonts.sh
```

`tools/ttf2gfx.py` renders each character with FreeType in 1-bit mode and
writes a bitmap font header (same layout as Adafruit GFX fonts) to `components/panel_ui/include/fonts/`. To try a new
font or size, copy one of the lines in `build_fonts.sh` and change the size
and name.

**The degree sign:** These bitmap fonts hold one continuous range of characters
(space to `~`), so `°` doesn't fit. The script draws `°` in the slot of the
backtick character, so in the code `` "`" `` prints a degree sign.

**MineDings:** these are Minecraft items, not weather symbols, so the weather
icons are separate pixel art (`tools/make_icons.py`). The teardrop (letter
`G`) works well for humidity. Run `bash tools/sim.sh` after trying another
letter to see it.

## Licenses (checked 27 Nov 2026)

| Font | License | OK for this panel? |
|---|---|---|
| **Coder's Crux** by NAL | CC BY 3.0 (embedded in the font file) | Yes. Credit the author (done in the header and here). |
| **Cubixcode** by LeoXLeoxxxxx | "100% Free" on dafont. Author's note: "You can use this police for everything you want, I won't care." | Yes. |
| **MineDings** by The Dab Master | CC BY-NC-SA 3.0 (embedded in the font file) | Yes for personal use. Non-commercial only. If you share the converted font, share it under the same license, with credit. |
| **Nightmare Codehack** by Chequered Ink | "Freeware, Non-Commercial: free for personal, non-profit use" ([Fontspace](https://www.fontspace.com/chequered-ink/nightmare-codehack)). Commercial use needs a paid license from [chequered.ink](https://chequered.ink/font-license/). | Yes for a personal desk panel. |

**If you copy or share this project:** GHOSTYYY is a personal, non-commercial
experiment, and the fonts are included on that basis. They belong to their
authors and keep their own licenses. Nightmare Codehack is free for personal,
non-profit use only, so check [Chequered Ink's terms](https://chequered.ink/font-license/)
before you use it for anything else. MineDings is non-commercial too, and needs
credit and the same license if you share it. Selling a panel like this would
need a commercial license for Nightmare Codehack and dropping MineDings.

Sources: the name tables inside each font file;
[Fontspace: Nightmare Codehack](https://www.fontspace.com/chequered-ink/nightmare-codehack);
[dafont: Cubixcode](https://www.dafont.com/cubixcode.font);
[CC BY 3.0](https://creativecommons.org/licenses/by/3.0/);
[CC BY-NC-SA 3.0](https://creativecommons.org/licenses/by-nc-sa/3.0/).
