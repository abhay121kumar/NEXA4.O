"""PS8 rendered-image check (retained tool + machine receipt).

Analyzes the mid-session screenshot the app takes at full load and writes
PS8-RENDER-CHECK-RECEIPT.json. Requirements (seventh review): the stool must
occupy a meaningful screen area and remain distinguishable from the
background. Checks, all computed from pixels:

  1. scene coverage: fraction of non-background pixels (luminance above the
     background band) in the scene region (below the HUD block) >= 10%;
  2. the stability-boundary ring is present (yellow-hue pixels);
  3. both COM markers are present (cyan-hue and magenta-hue pixels);
  4. the force arrow is present (red-hue pixels);
  5. the HUD text region is non-empty (top block has bright pixels).
"""

from __future__ import annotations

import hashlib
import json
import sys
from datetime import datetime, timezone
from pathlib import Path

from PIL import Image

HERE = Path(__file__).resolve().parent
SCREENSHOT = HERE / "NexaStool4D" / "Saved" / "PS8-RENDER-CHECK.png"
RECEIPT = HERE / "build-receipts" / "PS8-RENDER-CHECK-RECEIPT.json"


def classify(pixel) -> str:
    r, g, b = pixel[0], pixel[1], pixel[2]
    if max(r, g, b) < 25:
        return "background"
    if r > 150 and g > 150 and b < 100:
        return "yellow"
    if r < 120 and g > 150 and b > 150:
        return "cyan"
    if r > 150 and g < 120 and b > 150:
        return "magenta"
    if r > 140 and g < 90 and b < 90:
        return "red"
    return "lit"


def main() -> int:
    if not SCREENSHOT.exists():
        print("no screenshot found")
        return 2
    image = Image.open(SCREENSHOT).convert("RGB")
    width, height = image.size
    pixels = image.load()

    hud_bottom = int(height * 0.36)  # the HUD text block
    counts = {"background": 0, "yellow": 0, "cyan": 0, "magenta": 0,
              "red": 0, "lit": 0}
    hud_bright = 0
    scene_total = 0
    for y in range(height):
        for x in range(width):
            kind = classify(pixels[x, y])
            # overlay colors count over the WHOLE frame: the scene can
            # legitimately extend up into the HUD band (the arrow at the
            # seat top does), and no HUD text uses these hues here
            if kind in ("yellow", "cyan", "magenta", "red") \
                    and y >= hud_bottom // 2:
                counts[kind] += 1
            if y < hud_bottom:
                if kind != "background":
                    hud_bright += 1
            else:
                scene_total += 1
                if kind in ("background", "lit"):
                    counts[kind] += 1

    scene_visible = scene_total - counts["background"]
    coverage = scene_visible / scene_total if scene_total else 0.0
    checks = {
        "scene_coverage_fraction": round(coverage, 4),
        "scene_coverage_ok": coverage >= 0.10,
        "boundary_ring_yellow_pixels": counts["yellow"],
        "boundary_ring_ok": counts["yellow"] >= 100,
        "article_com_cyan_pixels": counts["cyan"],
        "article_com_ok": counts["cyan"] >= 20,
        "combined_com_magenta_pixels": counts["magenta"],
        "combined_com_ok": counts["magenta"] >= 20,
        "force_arrow_red_pixels": counts["red"],
        "force_arrow_ok": counts["red"] >= 10,
        "hud_bright_pixels": hud_bright,
        "hud_ok": hud_bright >= 2000,
    }
    passed = all(v for k, v in checks.items() if k.endswith("_ok"))
    receipt = {
        "schema_version": "ps8-render-check-receipt-v1.0",
        "utc": datetime.now(timezone.utc).isoformat(),
        "screenshot": SCREENSHOT.name,
        "screenshot_sha256": hashlib.sha256(
            SCREENSHOT.read_bytes()).hexdigest().upper(),
        "image_size": [width, height],
        "checks": checks,
        "passed": passed,
        "note": "colors are presentation encodings; this receipt proves "
                "visibility and overlay presence only, never physics",
    }
    RECEIPT.parent.mkdir(exist_ok=True)
    RECEIPT.write_text(json.dumps(receipt, indent=1), encoding="utf-8")
    print(json.dumps(checks, indent=1))
    print("PASSED:", passed)
    return 0 if passed else 1


if __name__ == "__main__":
    sys.exit(main())
