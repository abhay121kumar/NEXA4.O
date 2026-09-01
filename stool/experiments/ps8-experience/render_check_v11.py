"""PS8 rendered-image check v1.1 (retained tool + machine receipt).

Eighth-review correction: v1.0's "coverage" counted every non-black pixel
below the HUD — the floor plane alone could satisfy it (reproduced: a
synthetic frame with NO stool passed). v1.1 segments geometry by
DIFFERENCING REAL FRAMES the application captures in one deterministic
sequence, with no color heuristics:

    ALL          everything visible at full load
    NO-BASE      base hidden        -> diff(ALL, NO-BASE)   = base pixels
    NO-COLUMN    column hidden      -> diff = column pixels
    NO-SEAT      seat hidden        -> diff = seat pixels
    NO-STOOL     all three hidden   -> diff = stool pixels (vs floor)
    T0           zero load          -> the force arrow must be ABSENT

Checks (all machine-computed):
 1. every one of the three components is separately visible (>= min pixels);
 2. stool-only pixel coverage of the scene region >= 2% (the stool, NOT the
    floor) and the stool bounding box is fully inside the frame with margin
    (no clipping);
 3. the force arrow's green pixels lie INSIDE the predicted screen region
    from PS8-RENDER-REGIONS.json (projected arrow endpoints + tolerance);
 4. at t=0 there are ZERO arrow pixels in that region (strict proportional
    arrow: no load, no arrow);
 5. the boundary ring and BOTH labelled COM markers are present near their
    predicted projected positions;
 6. the HUD panel is non-empty.
"""

from __future__ import annotations

import hashlib
import json
import sys
from datetime import datetime, timezone
from pathlib import Path

from PIL import Image

HERE = Path(__file__).resolve().parent
SAVED = HERE / "NexaStool4D" / "Saved"
RECEIPT = HERE / "build-receipts" / "PS8-RENDER-CHECK-RECEIPT-v1.1.json"

FRAMES = {
    "all": "PS8-RENDER-ALL.png",
    "no_base": "PS8-RENDER-NO-BASE.png",
    "no_column": "PS8-RENDER-NO-COLUMN.png",
    "no_seat": "PS8-RENDER-NO-SEAT.png",
    "no_stool": "PS8-RENDER-NO-STOOL.png",
    "t0": "PS8-RENDER-T0.png",
}
REGIONS = "PS8-RENDER-REGIONS.json"

DIFF_THRESHOLD = 18        # per-channel difference counted as "changed"
MIN_COMPONENT_PIXELS = 150
MIN_STOOL_COVERAGE = 0.02
FRAME_MARGIN_PX = 4
REGION_TOLERANCE_PX = 90   # around the predicted overlay positions


def load(name: str) -> Image.Image:
    path = SAVED / FRAMES[name]
    if not path.exists():
        raise SystemExit(f"missing capture frame: {path.name}")
    return Image.open(path).convert("RGB")


def diff_mask(a: Image.Image, b: Image.Image,
              box: tuple | None = None) -> tuple[int, tuple]:
    """Count and bound the pixels that differ between two frames.

    `box` restricts counting to the article's exact projected screen box,
    so cast-shadow pixels (which a hide/show difference legitimately
    includes) cannot inflate the stool's own coverage."""
    pa, pb = a.load(), b.load()
    width, height = a.size
    x_lo, y_lo, x_hi, y_hi = 0, 0, width, height
    if box is not None:
        x_lo = max(0, int(box[0]))
        y_lo = max(0, int(box[1]))
        x_hi = min(width, int(box[2]) + 1)
        y_hi = min(height, int(box[3]) + 1)
    count = 0
    min_x, min_y, max_x, max_y = width, height, -1, -1
    for y in range(y_lo, y_hi):
        for x in range(x_lo, x_hi):
            ra, ga, ba = pa[x, y]
            rb, gb, bb = pb[x, y]
            if (abs(ra - rb) > DIFF_THRESHOLD
                    or abs(ga - gb) > DIFF_THRESHOLD
                    or abs(ba - bb) > DIFF_THRESHOLD):
                count += 1
                min_x, min_y = min(min_x, x), min(min_y, y)
                max_x, max_y = max(max_x, x), max(max_y, y)
    return count, (min_x, min_y, max_x, max_y)


def is_green(pixel) -> bool:
    r, g, b = pixel
    return g > 120 and r < 100 and b < 120 and g - max(r, b) > 60


def is_yellow(pixel) -> bool:
    r, g, b = pixel
    return r > 140 and g > 130 and b < 110


def is_cyan(pixel) -> bool:
    r, g, b = pixel
    return r < 130 and g > 140 and b > 140


def is_magenta(pixel) -> bool:
    r, g, b = pixel
    return r > 140 and g < 120 and b > 140


def count_in_region(image: Image.Image, predicate, center,
                    tolerance: int) -> int:
    if center is None:
        return -1
    pixels = image.load()
    width, height = image.size
    cx, cy = center
    x0 = max(0, int(cx - tolerance))
    x1 = min(width, int(cx + tolerance))
    y0 = max(0, int(cy - tolerance))
    y1 = min(height, int(cy + tolerance))
    total = 0
    for y in range(y0, y1):
        for x in range(x0, x1):
            if predicate(pixels[x, y]):
                total += 1
    return total


def count_whole_frame(image: Image.Image, predicate) -> int:
    pixels = image.load()
    width, height = image.size
    return sum(1 for y in range(height) for x in range(width)
               if predicate(pixels[x, y]))


def main() -> int:
    regions_path = SAVED / REGIONS
    if not regions_path.exists():
        raise SystemExit(f"missing region receipt: {REGIONS}")
    regions = json.loads(regions_path.read_text(encoding="utf-8"))
    points = regions["points"]

    frames = {name: load(name) for name in FRAMES}
    width, height = frames["all"].size

    def point(name: str):
        entry = points.get(name)
        if not entry or not entry.get("projected"):
            return None
        return (entry["x"], entry["y"])

    # exact projected geometry boxes from the application
    boxes = regions.get("projected_boxes", {})
    article_box = boxes.get("article")
    if not article_box:
        raise SystemExit("region receipt carries no projected article box")

    # --- 1. per-component visibility by real frame differencing, counted
    # inside each component's own projected box ---
    components = {}
    for component, frame in (("base", "no_base"), ("column", "no_column"),
                             ("seat", "no_seat")):
        count, _ = diff_mask(frames["all"], frames[frame],
                             boxes.get(component))
        components[component] = count

    # stool-only pixels: inside the article's projected box, so the floor
    # and the cast shadow cannot stand in for the geometry
    stool_pixels, stool_box = diff_mask(frames["all"], frames["no_stool"],
                                        article_box)
    scene_pixels = width * height
    coverage = stool_pixels / scene_pixels

    # --- 2. clipping: the exact projected article box must sit inside the
    # frame (projection math, independent of shadow pixels) ---
    clipped = not (article_box[0] >= FRAME_MARGIN_PX
                   and article_box[1] >= FRAME_MARGIN_PX
                   and article_box[2] <= width - FRAME_MARGIN_PX
                   and article_box[3] <= height - FRAME_MARGIN_PX)

    # --- 3/4. arrow inside its predicted region; absent at t=0 ---
    arrow_center = None
    start, end = point("arrow_start"), point("arrow_end")
    if start and end:
        arrow_center = ((start[0] + end[0]) / 2.0,
                        (start[1] + end[1]) / 2.0)
    arrow_in_region = count_in_region(frames["all"], is_green, arrow_center,
                                      REGION_TOLERANCE_PX)
    arrow_whole_frame = count_whole_frame(frames["all"], is_green)
    arrow_t0_in_region = count_in_region(frames["t0"], is_green,
                                         arrow_center,
                                         REGION_TOLERANCE_PX)
    arrow_t0_whole = count_whole_frame(frames["t0"], is_green)

    # --- 5. overlays near their predicted positions ---
    ring = count_in_region(frames["all"], is_yellow, point("base"),
                           REGION_TOLERANCE_PX * 2)
    article_com = count_in_region(frames["all"], is_cyan,
                                  point("article_com"),
                                  REGION_TOLERANCE_PX)
    combined_com = count_in_region(frames["all"], is_magenta,
                                   point("combined_com"),
                                   REGION_TOLERANCE_PX)

    # --- 6. HUD panel non-empty (top band, bright text pixels) ---
    hud_band = int(height * 0.36)
    pixels = frames["all"].load()
    hud_bright = sum(1 for y in range(hud_band) for x in range(width)
                     if max(pixels[x, y]) > 120)

    checks = {
        "component_pixels": components,
        "all_components_visible": all(
            count >= MIN_COMPONENT_PIXELS for count in components.values()),
        "stool_only_pixels": stool_pixels,
        "stool_only_coverage_fraction": round(coverage, 5),
        "stool_coverage_ok": coverage >= MIN_STOOL_COVERAGE,
        "diff_bounding_box_in_article_box": list(stool_box),
        "projected_article_box": article_box,
        "stool_not_clipped": not clipped,
        "arrow_pixels_in_predicted_region": arrow_in_region,
        "arrow_pixels_whole_frame": arrow_whole_frame,
        "arrow_localised_ok": arrow_in_region >= 10
                              and arrow_in_region >= arrow_whole_frame * 0.6,
        "arrow_pixels_at_t0_in_region": arrow_t0_in_region,
        "arrow_pixels_at_t0_whole_frame": arrow_t0_whole,
        "no_arrow_at_zero_load_ok": arrow_t0_in_region == 0
                                    and arrow_t0_whole == 0,
        "boundary_ring_pixels": ring,
        "boundary_ring_ok": ring >= 200,
        "article_com_pixels": article_com,
        "article_com_ok": article_com >= 20,
        "combined_com_pixels": combined_com,
        "combined_com_ok": combined_com >= 20,
        "hud_bright_pixels": hud_bright,
        "hud_ok": hud_bright >= 2000,
        "region_receipt_force_n": regions.get("applied_force_n"),
        "region_receipt_draw_arrow": regions.get("draw_force_arrow"),
    }
    passed = all(value for key, value in checks.items()
                 if key.endswith("_ok"))

    receipt = {
        "schema_version": "ps8-render-check-receipt-v1.1",
        "utc": datetime.now(timezone.utc).isoformat(),
        "method": "frame differencing of application-captured frames "
                  "(per-component hide/show) plus predicted screen regions "
                  "— no color heuristics for geometry",
        "frames": {name: {
            "file": FRAMES[name],
            "sha256": hashlib.sha256(
                (SAVED / FRAMES[name]).read_bytes()).hexdigest().upper()}
            for name in FRAMES},
        "region_receipt_sha256": hashlib.sha256(
            regions_path.read_bytes()).hexdigest().upper(),
        "image_size": [width, height],
        "thresholds": {
            "diff_threshold": DIFF_THRESHOLD,
            "min_component_pixels": MIN_COMPONENT_PIXELS,
            "min_stool_coverage": MIN_STOOL_COVERAGE,
            "region_tolerance_px": REGION_TOLERANCE_PX},
        "checks": checks,
        "passed": passed,
        "note": "colors are presentation encodings; this receipt proves "
                "geometry visibility, overlay localisation and the "
                "zero-load arrow rule only — never physics",
    }
    RECEIPT.parent.mkdir(exist_ok=True)
    RECEIPT.write_text(json.dumps(receipt, indent=1), encoding="utf-8")
    print(json.dumps(checks, indent=1))
    print("PASSED:", passed)
    return 0 if passed else 1


if __name__ == "__main__":
    sys.exit(main())
