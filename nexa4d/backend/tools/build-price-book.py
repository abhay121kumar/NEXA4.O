# Builds backend/assets/knowledge/vocabulary/price-book-v1.json - the price book of a finished house's list
# (nexa/revision/bill_of_materials.hpp) - from the four research files of 2026-11-08, kept since 2026-11-13 in
# resources/prices/shop-prices/2026-11-08/ (written 2026-11-08 as an agent script; moved into the project's tools with
# the resources, docs/architecture/RESOURCES-FOLDER-RULES.md):
#   structure-materials-prices.json, finishes-openings-prices.json, services-furniture-prices.json (Indian stores' offers)
#   norms-and-wages.json (CPWD Delhi Analysis of Rates 2023 norms; Odisha's minimum wages from 2026-10-01)
# Every norm number is read from norms-and-wages.json by its own entry (never retyped); every conversion this script adds
# is named in the book as a convention with its reason. Offers unfit for the item are left out, each with why.
# Run, from nexa4d/: python -I backend/tools/build-price-book.py resources/prices/shop-prices/2026-11-08 <out file>
import json
import sys
from pathlib import Path

sys.stdout.reconfigure(encoding="utf-8")
src, out = Path(sys.argv[1]), Path(sys.argv[2])
SQFT = 10.7639           # sq ft in a m2 (exact by definition of the foot)
SAND_T_PER_M3 = 1.6      # convention: the stores' own cft-to-tonne conversions for sand (22.07 cft a tonne)
AGG_T_PER_M3 = 1.5       # convention: the stores' own cft-to-tonne conversions for aggregate (23.54 cft a tonne)
WIRES_PER_RUN = 3        # convention: phase, neutral and earth in every wiring run

offers_by_kind, left_out = {}, []
for name in ("structure-materials-prices.json", "finishes-openings-prices.json", "services-furniture-prices.json"):
    for it in json.loads((src / name).read_text(encoding="utf-8"))["items"]:
        keep = []
        for o in it.get("offers", []):
            text = " ".join(str(o.get(k, "")) for k in ("product", "listed_price", "delivery_note", "quality_marks")).lower()
            why = None
            if not isinstance(o.get("price_inr"), (int, float)) or o["price_inr"] <= 0:
                why = "no price"
            elif it["kind"] == "exterior_wpc_cladding_louvers" and ("indoor" in text or "interior" in text) and "outdoor" not in text and "exterior" not in text:
                why = "an indoor product, for comparison only"
            elif it["kind"] == "pvc_conduit_pipe_20_25mm" and "flexible" in text:
                why = "flexible conduit, not the rigid conduit wiring is laid in"
            elif "currently unavailable" in text or "out of stock" in text:
                why = "not on sale"
            if why:
                left_out.append(f"{it['kind']}: {o.get('store')} {o.get('product','')[:50]} - {why}")
                continue
            keep.append({k: o.get(k) for k in ("store", "product", "brand", "price_inr", "listed_price", "rating", "ratings_count", "quality_marks", "url", "how_read") if o.get(k) not in (None, "")})
        offers_by_kind[it["kind"]] = keep

nw = json.loads((src / "norms-and-wages.json").read_text(encoding="utf-8"))


def norm(starts, clause_has=None):
    for n in nw["norms"]:
        if n.get("work", "").startswith(starts) and (clause_has is None or clause_has in n.get("source", {}).get("item_or_clause", "")):
            return n
    raise SystemExit(f"no norm starting {starts!r} {clause_has or ''}")


def qty(n, material_has):
    total = 0.0
    for m in n["materials"]:
        if material_has in m.get("material", "") and isinstance(m.get("qty"), (int, float)):
            total += m["qty"]
    return total


def labour(n):
    days = {}
    for l in n.get("labour", []):
        t = l.get("trade", "")
        trade = "mason" if t.startswith("mason") else "painter" if t.startswith("painter") else "helper" if t.startswith("helper") else \
            "water carrier" if t.startswith("water carrier") else "floor polisher" if t.startswith("floor polisher") else t
        if isinstance(l.get("qty"), (int, float)):
            days[trade] = days.get(trade, 0.0) + l["qty"]
    return [{"trade": k, "days_per_unit": round(v, 6)} for k, v in days.items()]


def source(n):
    s = n.get("source", {})
    return f"{s.get('issuer', '')}, {s.get('title', '')}, {s.get('item_or_clause', '')}, page {s.get('page', '')}".strip(", ")


rcc = norm("Reinforced cement concrete 1:1.5:3 (M20 nominal) in beams")
brick = norm("Brick masonry, one brick (230 mm) wall", "6.4")
plaster_in = norm("12 mm cement plaster 1:6")
plaster_out = norm("20 mm cement plaster 1:4")
tile = norm("Vitrified floor tiles 600 x 600 mm (IS 15622) on 20 mm cement mortar")
granite = norm("Polished granite stone flooring")
putty = norm("White cement based wall putty")
primer = norm("Priming coat")
emulsion = norm("Wall painting with acrylic emulsion paint (low VOC), two coats")
exterior = norm("Exterior walls: acrylic smooth exterior paint")
WALLS = ["wall|plaster", "wall|concrete", "wall|warm white"]
INSIDE = [f"drawn.{w}.face_m2" for w in WALLS] + ["drawn.partition|plaster.face_m2", "drawn.partition|plaster.face_m2"]   # a partition: both faces
OUTSIDE = [f"drawn.{w}.face_m2" for w in WALLS]

works = [
    {"id": "concrete", "name": "RCC M20 slabs and foundation", "unit": "m3", "from": ["drawn.slab|concrete.volume_m3", "drawn.roof|concrete.volume_m3"], "source": source(rcc),
     "materials": [{"item": "cement_opc_53", "per_unit": qty(rcc, "cement")},
                   {"item": "sand_river", "per_unit": round(qty(rcc, "sand") * SAND_T_PER_M3, 4)},
                   {"item": "aggregate_20mm", "per_unit": round(qty(rcc, "aggregate") * AGG_T_PER_M3, 4)},
                   {"item": "tmt_fe500d", "unknown_why": "how much steel depends on a structural design, which NEXA does not make"}],
     "labour": labour(rcc)},
    {"id": "roof_waterproofing", "name": "waterproofing of a flat roof", "unit": "m2", "from": ["drawn.roof|concrete.face_m2"],
     "source": "CPWD Delhi Analysis of Rates 2023, item 22.6 (the coating in kg a m2)",
     "materials": [{"item": "roof_waterproofing_coating", "unknown_why": "the official norm gives the coating in kg a m2 and the stores sell it by the litre"}]},
    {"id": "masonry", "name": "230 mm brick walls in cement mortar 1:6", "unit": "m3", "from": [f"drawn.{w}.volume_m3" for w in WALLS] + ["drawn.partition|plaster.volume_m3"], "source": source(brick),
     "materials": [{"item": "brick_red_clay", "per_unit": round(qty(brick, "bricks") / 1000.0, 4)},
                   {"item": "cement_opc_53", "per_unit": qty(brick, "cement")},
                   {"item": "sand_river", "per_unit": round(qty(brick, "sand") * SAND_T_PER_M3, 4)}],
     "labour": labour(brick)},
    {"id": "plaster_inside", "name": "12 mm plaster 1:6 inside", "unit": "m2", "from": INSIDE, "source": source(plaster_in),
     "materials": [{"item": "cement_opc_53", "per_unit": qty(plaster_in, "cement")}, {"item": "sand_river", "per_unit": round(qty(plaster_in, "sand") * SAND_T_PER_M3, 5)}],
     "labour": labour(plaster_in)},
    {"id": "plaster_outside", "name": "20 mm plaster 1:4 outside", "unit": "m2", "from": OUTSIDE, "source": source(plaster_out),
     "materials": [{"item": "cement_opc_53", "per_unit": qty(plaster_out, "cement")}, {"item": "sand_river", "per_unit": round(qty(plaster_out, "sand") * SAND_T_PER_M3, 5)}],
     "labour": labour(plaster_out)},
    {"id": "putty", "name": "wall putty inside", "unit": "m2", "from": INSIDE, "source": source(putty), "materials": [{"item": "wall_putty", "per_unit": qty(putty, "putty")}], "labour": labour(putty)},
    {"id": "primer", "name": "primer inside", "unit": "m2", "from": INSIDE, "source": source(primer), "materials": [{"item": "primer_wall", "per_unit": qty(primer, "primer")}], "labour": labour(primer)},
    {"id": "paint_inside", "name": "emulsion paint, two coats, inside", "unit": "m2", "from": INSIDE, "source": source(emulsion), "materials": [{"item": "paint_interior_emulsion", "per_unit": qty(emulsion, "emulsion")}], "labour": labour(emulsion)},
    {"id": "paint_outside", "name": "exterior paint with its primer", "unit": "m2", "from": OUTSIDE, "source": source(exterior),
     "materials": [{"item": "paint_exterior_emulsion", "per_unit": qty(exterior, "exterior paint")}, {"item": "primer_wall", "per_unit": qty(exterior, "primer")}], "labour": labour(exterior)},
    {"id": "floor_tile", "name": "tiles on cement mortar where people cook or wash", "unit": "m2", "from": ["drawn.room|ceramic.face_m2"],
     "source": source(tile) + " (the vitrified-tile norm, used for the anti-skid ceramic tile too)",
     "materials": [{"item": "ceramic_antiskid_bathroom_floor_tile", "per_unit": round(qty(tile, "tile") * SQFT, 4)}, {"item": "cement_opc_53", "per_unit": qty(tile, "cement")},
                   {"item": "sand_river", "per_unit": round(qty(tile, "sand") * SAND_T_PER_M3, 5)}], "labour": labour(tile)},
    {"id": "floor_stone", "name": "granite where people pass", "unit": "m2", "from": ["drawn.room|stone.face_m2"], "source": source(granite),
     "materials": [{"item": "granite_flooring", "per_unit": round(qty(granite, "granite") * SQFT, 4)}, {"item": "cement_opc_53", "per_unit": qty(granite, "cement")},
                   {"item": "sand_river", "per_unit": round(qty(granite, "sand") * SAND_T_PER_M3, 5)}], "labour": labour(granite)},
    {"id": "floor_oak", "name": "engineered oak where people live and sleep", "unit": "m2", "from": ["drawn.room|oak.face_m2"], "source": "the floor as drawn; no official norm found for laying it (no wastage, no labour)",
     "materials": [{"item": "engineered_oak_flooring", "per_unit": SQFT}]},
    {"id": "glazing", "name": "glazed aluminium windows and glass walls, by the glass drawn", "unit": "m2", "from": ["drawn.wall|glass.face_m2"], "source": "the glass as drawn",
     "materials": [{"item": "aluminium_sliding_window_glazed", "per_unit": SQFT}]},
    {"id": "doors", "name": "doors", "unit": "piece", "from": ["openings.door.count"], "source": "the doors planned",
     "materials": [{"item": "internal_flush_door_30_32mm", "per_unit": 1}, {"item": "door_frame_wood_or_wpc", "per_unit": 1}, {"item": "door_hardware_set", "per_unit": 1}]},
    {"id": "stone_cladding", "name": "stone cladding", "unit": "m2", "from": ["drawn.wall|ledge stone.face_m2"], "source": "the stone drawn", "materials": [{"item": "ledge_stone_wall_cladding", "per_unit": SQFT}]},
    {"id": "wood_cladding", "name": "wood cladding", "unit": "m2", "from": ["drawn.wall|wood siding.face_m2"], "source": "the boards drawn", "materials": [{"item": "exterior_wpc_cladding_louvers", "per_unit": SQFT}]},
    {"id": "water_pipes", "name": "water pipes", "unit": "m", "from": ["runs.water_supply.length_m"], "source": "the runs planned", "materials": [{"item": "cpvc_pipe_3_4_inch", "per_unit": 1}]},
    {"id": "drain_pipes", "name": "drain pipes", "unit": "m", "from": ["runs.drainage.length_m"], "source": "the runs planned", "materials": [{"item": "swr_drainage_pipe_110mm", "per_unit": 1}]},
    {"id": "wiring", "name": "wiring in conduit", "unit": "m", "from": ["runs.electricity.length_m"], "source": f"the runs planned; {WIRES_PER_RUN} wires a run (phase, neutral, earth), a convention",
     "materials": [{"item": "copper_wire_1_5_sqmm_fr_90m", "per_unit": round(WIRES_PER_RUN / 90.0, 6)}, {"item": "pvc_conduit_pipe_20_25mm", "per_unit": 1}]},
]
FITTINGS = {"sofa": ["sofa_3_seater"], "bed": ["double_bed_queen", "mattress_queen"], "table": ["dining_table_4_seater_set"], "fan": ["ceiling_fan_1200mm"],
            "light": ["led_bulb_9w"], "switch": ["modular_switch_6a"], "socket": ["modular_socket_6_16a"], "sink": ["kitchen_sink_ss_single_bowl", "pillar_tap"],
            "basin": ["wash_basin_wall_mounted", "pillar_tap"], "wc": ["western_wc_with_seat"], "shower": ["shower_set_overhead_arm_mixer"], "board": ["mcb_distribution_board_8way_with_mcbs"]}
for kind, items in FITTINGS.items():
    works.append({"id": f"fitting_{kind}", "name": kind, "unit": "piece", "from": [f"fittings.{kind}"], "source": "the fittings planned", "materials": [{"item": i, "per_unit": 1} for i in items]})

NAMES = {
    "cement_opc_53": ("bag of cement", "bags of cement", True), "sand_river": ("tonne of sand", "tonnes of sand", False),
    "aggregate_20mm": ("tonne of stone aggregate", "tonnes of stone aggregate", False), "tmt_fe500d": ("kg of steel bars", "steel bars", True),
    "brick_red_clay": ("thousand bricks", "thousand bricks", True), "wall_putty": ("kg of wall putty", "kg of wall putty", True),
    "primer_wall": ("litre of primer", "litres of primer", True), "paint_interior_emulsion": ("litre of inside paint", "litres of inside paint", True),
    "paint_exterior_emulsion": ("litre of outside paint", "litres of outside paint", True),
    "roof_waterproofing_coating": ("litre of roof waterproofing", "roof waterproofing", True),
    "ceramic_antiskid_bathroom_floor_tile": ("sq ft of anti-skid floor tiles", "sq ft of anti-skid floor tiles", True),
    "granite_flooring": ("sq ft of granite", "sq ft of granite", True), "engineered_oak_flooring": ("sq ft of oak flooring", "sq ft of oak flooring", True),
    "aluminium_sliding_window_glazed": ("sq ft of glazed aluminium windows", "sq ft of glazed aluminium windows", True),
    "internal_flush_door_30_32mm": ("flush door", "flush doors", True), "door_frame_wood_or_wpc": ("door frame", "door frames", True),
    "door_hardware_set": ("door lock and hinges set", "door lock and hinges sets", True),
    "ledge_stone_wall_cladding": ("sq ft of stone cladding", "sq ft of stone cladding", True), "exterior_wpc_cladding_louvers": ("sq ft of wood cladding", "sq ft of wood cladding", True),
    "cpvc_pipe_3_4_inch": ("metre of water pipe", "metres of water pipe", True), "swr_drainage_pipe_110mm": ("metre of drain pipe", "metres of drain pipe", True),
    "copper_wire_1_5_sqmm_fr_90m": ("coil of wire (90 m)", "coils of wire (90 m)", True), "pvc_conduit_pipe_20_25mm": ("metre of conduit", "metres of conduit", True),
    "sofa_3_seater": ("sofa", "sofas", True), "double_bed_queen": ("queen bed", "queen beds", True), "mattress_queen": ("mattress", "mattresses", True),
    "dining_table_4_seater_set": ("dining set", "dining sets", True), "ceiling_fan_1200mm": ("ceiling fan", "ceiling fans", True), "led_bulb_9w": ("LED bulb", "LED bulbs", True),
    "modular_switch_6a": ("switch", "switches", True), "modular_socket_6_16a": ("socket", "sockets", True), "kitchen_sink_ss_single_bowl": ("kitchen sink", "kitchen sinks", True),
    "pillar_tap": ("tap", "taps", True), "wash_basin_wall_mounted": ("wash basin", "wash basins", True), "western_wc_with_seat": ("WC", "WCs", True),
    "shower_set_overhead_arm_mixer": ("shower set", "shower sets", True), "mcb_distribution_board_8way_with_mcbs": ("distribution board with MCBs", "distribution boards with MCBs", True),
}
items = []
for iid, (one, many, whole) in NAMES.items():
    if iid not in offers_by_kind:
        raise SystemExit(f"no research entry for {iid}")
    items.append({"id": iid, "one": one, "many": many, "whole": whole, "offers": [] if iid == "tmt_fe500d" else offers_by_kind[iid]})

odisha = {w["skill"]: w for w in nw["wages"] if str(w.get("place", "")).startswith("Odisha")}
GRADE = {"mason": "skilled", "painter": "skilled", "helper": "unskilled", "water carrier": "semi-skilled", "floor polisher": "semi-skilled", "mate": "semi-skilled"}
wages = []
for trade, skill in GRADE.items():
    w = odisha[skill]
    s = w.get("source", {})
    wages.append({"trade": trade, "name": trade, "inr_per_day": w["inr_per_day"], "skill": skill,
                  "source": f"{s.get('issuer', '')}, {s.get('title', '')}, effective {w.get('effective_from', '')} ({w.get('place', '')[:60]})"})

book = {
    "schema": "nexa.price-book.v1", "currency": "INR", "collected_on": "2026-11-08",
    "what_this_is": "The price book of a finished house's list (the owner, 2026-11-07/08: every item bought where the deal is best; 'Everything from stores'): Indian stores' offers per item, read on 2026-11-08 (most on the store's own page; B2B asking prices may leave out GST, freight and minimum orders), the official norms of materials and labour per unit of work (CPWD Delhi Analysis of Rates 2023, the edition in force), and Odisha's minimum wages from 2026-10-01. Built by backend/tools/build-price-book.py from the research files in resources/prices/shop-prices/2026-11-08/.",
    "place": "stores across India online; wages of Odisha (where the rates NEXA has are for)",
    "conventions": {"sand_tonnes_per_m3": SAND_T_PER_M3, "aggregate_tonnes_per_m3": AGG_T_PER_M3, "wires_per_run": WIRES_PER_RUN,
                    "why": "the stores sell sand and aggregate by the tonne and the norms give m3: the stores' own cft-to-tonne conversions; a wiring run carries phase, neutral and earth. Conventions, not a document's numbers."},
    "choose": {"min_rating": 4.0, "min_ratings": 20, "marks": ["ISI", "BIS", "IS ", "IS:", "ISO"],
               "says": "the cheapest offer that shows decent quality - rated 4 or more by 20 or more buyers, or carrying a certification mark (ISI, BIS, an IS code, ISO); a description alone is not a mark; with none, the cheapest, said so"},
    "works": works, "items": items, "wages": wages, "left_out": left_out,
}
out.write_text(json.dumps(book, indent=1, ensure_ascii=False), encoding="utf-8")
print(f"{len(works)} works, {len(items)} items, {sum(len(i['offers']) for i in items)} offers, {len(wages)} wages, {len(left_out)} offers left out -> {out}")
for l in left_out:
    print("  left out:", l)
