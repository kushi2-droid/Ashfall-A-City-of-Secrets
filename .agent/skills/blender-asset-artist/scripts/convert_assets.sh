#!/usr/bin/env bash
# Validate and convert ASHFALL PNG assets with grit.
# Usage: convert_assets.sh <png_dir> [out_dir]
#   Files named *_tiles.png or tileset_*.png are converted as background tilesets + maps;
#   every other PNG is converted as a sprite. Sprite size comes from the PNG (must be a
#   multiple of 8 in both dimensions, max 64).
set -u
SRC="${1:-}"
OUT="${2:-build/assets}"

if [ -z "$SRC" ] || [ ! -d "$SRC" ]; then
  echo "usage: $0 <png_dir> [out_dir]" >&2
  exit 2
fi

# 1) Always validate dimensions (needs python3 + Pillow); this works without grit.
python3 - "$SRC" <<'PY'
import sys, glob, os
try:
    from PIL import Image
except ImportError:
    print("WARN: Pillow missing; dimension and palette checks skipped"); sys.exit(0)
bad = 0
for p in sorted(glob.glob(os.path.join(sys.argv[1], "**", "*.png"), recursive=True)):
    im = Image.open(p)
    w, h = im.size
    problems = []
    if w % 8 or h % 8: problems.append("size %dx%d is not a multiple of 8" % (w, h))
    base = os.path.basename(p)
    is_tiles = base.endswith("_tiles.png") or base.startswith("tileset_")
    if not is_tiles and (w > 64 or h > 64): problems.append("sprite larger than 64x64")
    if im.mode == "P":
        n = len(im.getcolors(maxcolors=256) or [])
        if n > 16: problems.append("%d palette entries (max 16 incl. transparent)" % n)
    else:
        rgba = im.convert("RGBA")
        colors = {c for c in rgba.getdata() if c[3] > 0}
        if len(colors) > 15: problems.append("%d opaque colors (max 15 + transparent); quantize first" % len(colors))
        if any(0 < c[3] < 255 for c in rgba.getdata()): problems.append("semi-transparent pixels (anti-aliased fringe)")
    if problems:
        bad += 1
        print("FAIL %s: %s" % (p, "; ".join(problems)))
    else:
        print("ok   %s (%dx%d)" % (p, w, h))
print("%d file(s) failed validation" % bad)
sys.exit(1 if bad else 0)
PY
VAL=$?
[ $VAL -ne 0 ] && { echo "Fix validation failures before converting."; exit 1; }

# 2) Convert with grit if available.
if ! command -v grit >/dev/null 2>&1; then
  echo "grit not found: validation passed but nothing was converted. Install devkitPro (grit) to continue."
  exit 3
fi
mkdir -p "$OUT"
find "$SRC" -name '*.png' | sort | while read -r png; do
  base=$(basename "$png")
  if [[ "$base" == *_tiles.png || "$base" == tileset_* ]]; then
    ( cd "$OUT" && grit "$(realpath "$png")" -gt -gB4 -m -mRtf -mLs -p -ftc )
  else
    read -r w h < <(python3 -c "from PIL import Image;import sys;w,h=Image.open(sys.argv[1]).size;print(w//8,h//8)" "$png")
    ( cd "$OUT" && grit "$(realpath "$png")" -gt -gB4 -Mw "$w" -Mh "$h" -p -ftc )
  fi
done
echo "Converted assets are in $OUT. Inspect them in mGBA (View sprites / palette / map)."
