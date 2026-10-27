# Agent harness (2026-10-23): enlarge one region of a Studio picture so a small building can be looked at closely.
#   python -I crop-picture.py SOURCE.png LEFT TOP RIGHT BOTTOM SCALE OUT.png
# Reads the source only; writes OUT.png (put it under third_party/ai_agent_debugging/pictures/).
import sys
from PIL import Image

src, l, t, r, b, scale, out = sys.argv[1], *map(int, sys.argv[2:7]), sys.argv[7]
img = Image.open(src).crop((l, t, r, b))
img = img.resize((img.width * scale, img.height * scale), Image.LANCZOS)
img.save(out)
print(f"wrote {out} {img.width}x{img.height}")
