#!/bin/sh
# Paints everything again, and makes the masks and the palettes. PYTHON is a
# Python with Pillow.
set -e
cd "$(dirname "$0")/../.."
P="${PYTHON:-python3}"
"$P" -B tools/art/tiles.py
"$P" -B tools/art/sprites.py
"$P" -B tools/art/screens.py
"$P" -B tools/masks.py palette street art/street/a.png
"$P" -B tools/masks.py palette sprites art/street/a.png
"$P" -B tools/masks.py palette title art/title/screen.png
"$P" -B tools/masks.py palette loading art/loading/screen.png
"$P" -B tools/masks.py make
"$P" -B tools/masks.py check
