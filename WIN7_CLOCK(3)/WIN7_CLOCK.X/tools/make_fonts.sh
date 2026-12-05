#!/bin/sh
# Regenerates clk_font_*.c in the project folder (Python 3 + Pillow, Open Sans TTF).
OS="${OPEN_SANS:-/usr/share/fonts/truetype/google-fonts/ofl/opensans/OpenSans[wdth,wght].ttf}"
D="$(dirname "$0")/.."
P="$(dirname "$0")/make_font.py"
python3 "$P" "$OS" 12 clk_font_small  "$D/clk_font_small.c"  --var Regular
python3 "$P" "$OS" 17 clk_font_medium "$D/clk_font_medium.c" --var Regular
python3 "$P" "$OS" 17 clk_font_bold   "$D/clk_font_bold.c"   --var SemiBold
python3 "$P" "$OS" 56 clk_font_large  "$D/clk_font_large.c"  --var SemiBold --first 0x30 --last 0x3A
