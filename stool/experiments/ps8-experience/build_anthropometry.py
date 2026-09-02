"""Build the occupant anthropometry dataset for PS8 from ANSUR II raw data.

Discipline: nothing here is authored. Percentiles are COMPUTED from the raw
subject rows of the public ANSUR II release, and the two independently
hosted copies are cross-checked against each other before any value is
emitted. If the copies disagree on any emitted value, this script fails and
writes nothing -- the application then refuses to place an occupant.

Source: Gordon, C.C. et al., "2012 Anthropometric Survey of U.S. Army
Personnel: Methods and Summary Statistics", Natick/TR-15/007, U.S. Army
Natick Soldier Research, Development and Engineering Center. Public release,
unlimited distribution.

Units in the source file, established by inspecting the raw rows rather than
assumed: linear measures are whole MILLIMETRES (stature 1776 = 1.776 m) and
weight is TENTHS OF A KILOGRAM (weightkg 815 = 81.5 kg). This script
converts to metres and kilograms, records the conversion for every measure,
and prints values back in human units so a wrong assumption is visible
immediately -- which is how the first version's error was caught.
"""
import csv
import hashlib
import json
import sys
from pathlib import Path

DATA = Path(__file__).parent / "data" / "anthropometry"
OUT = DATA / "PS8-ANTHROPOMETRY-ANSUR2-v1.0.json"

# The measures the stool actually needs, and WHY each one is needed.
# key -> (ANSUR II column, unit conversion, purpose)
MEASURES = {
    "stature": ("stature", "mm_to_m",
                "overall height; sets the whole segment scale"),
    "sitting_height": ("sittingheight", "mm_to_m",
                       "seated height, eye/head clearance"),
    "popliteal_height": ("poplitealheight", "mm_to_m",
                         "underside of knee to floor when seated: decides "
                         "whether the feet reach the floor or the footring"),
    "buttock_popliteal_length": ("buttockpopliteallength", "mm_to_m",
                                 "seated thigh length: seat depth and thigh "
                                 "clearance at the seat front edge"),
    "elbow_rest_height": ("elbowrestheight", "mm_to_m",
                          "seat surface to elbow: decides whether the elbow "
                          "lands at the bench height"),
    "thigh_clearance": ("thighclearance", "mm_to_m",
                        "seated thigh thickness: clearance under a bench"),
    "hip_breadth_sitting": ("hipbreadthsitting", "mm_to_m",
                            "seated hip width: seat width and pressure area"),
    "shoulder_elbow_length": ("shoulderelbowlength", "mm_to_m",
                              "upper arm: forward reach chain"),
    "forearm_hand_length": ("forearmhandlength", "mm_to_m",
                            "forearm plus hand: forward reach chain"),
    "biacromial_breadth": ("biacromialbreadth", "mm_to_m",
                           "shoulder width"),
    "buttock_knee_length": ("buttockkneelength", "mm_to_m",
                            "seated buttock to front of knee: how far the "
                            "knee projects past the seat front edge"),
    "knee_height_sitting": ("kneeheightsitting", "mm_to_m",
                            "floor to top of knee when seated: clearance "
                            "under a bench"),
    "acromial_height": ("acromialheight", "mm_to_m",
                        "standing floor-to-shoulder; with stature it gives "
                        "the head-top-to-shoulder drop, which is the same "
                        "seated, so the seated shoulder height is derived "
                        "rather than assumed"),
    "thumb_tip_reach": ("thumbtipreach", "mm_to_m",
                        "measured functional forward reach, shoulder to "
                        "thumb tip: whether the work can be reached at all"),
    "eye_height_sitting": ("eyeheightsitting", "mm_to_m",
                           "seat surface to eye: sight line to the work"),
    "overhead_reach_sitting": ("overheadfingertipreachsitting", "mm_to_m",
                               "seated overhead reach: how high can be "
                               "reached WITHOUT standing on the seat"),
    "foot_length": ("footlength", "mm_to_m",
                    "foot length: how far the foot projects forward of the "
                    "ankle, so the drawn foot is a measurement and not a "
                    "guessed stub"),
    "lateral_malleolus_height": ("lateralmalleolusheight", "mm_to_m",
                                 "ankle joint height above the floor: the "
                                 "bottom of the lower-leg segment"),
    "weight_kg": ("weightkg", "tenth_kg_to_kg",
                  "body mass: the load the stool actually carries"),
}

PERCENTILES = [5, 50, 95]


def convert(raw, kind):
    if kind == "mm_to_m":
        return raw / 1000.0           # whole millimetres -> metres
    if kind == "tenth_kg_to_kg":
        return raw / 10.0             # tenths of a kg -> kg
    raise ValueError(kind)


def normalise_header(name):
    return name.strip().lower().replace(" ", "").replace("_", "")


def read_column(path, column):
    """Return the raw integer values of one column, as written in the file."""
    with open(path, "r", encoding="latin-1", newline="") as handle:
        reader = csv.reader(handle)
        header = next(reader)
        index = None
        for position, name in enumerate(header):
            if normalise_header(name) == column:
                index = position
                break
        if index is None:
            raise KeyError(f"{column} not in {path.name}")
        values = []
        for row in reader:
            if index >= len(row):
                continue
            text = row[index].strip()
            if not text:
                continue
            values.append(float(text))
        return values


def percentile_nearest_rank(sorted_values, percentile):
    """Nearest-rank percentile: no interpolation, no invented values.

    The returned number is an ACTUAL measurement from an actual subject, so
    it cannot be an artefact of an averaging choice.
    """
    if not sorted_values:
        raise ValueError("empty sample")
    count = len(sorted_values)
    rank = int(-(-percentile * count // 100))       # ceil(p*n/100)
    rank = max(1, min(count, rank))
    return sorted_values[rank - 1]


def sha256_of(path):
    digest = hashlib.sha256()
    with open(path, "rb") as handle:
        for chunk in iter(lambda: handle.read(1 << 16), b""):
            digest.update(chunk)
    return digest.hexdigest().upper()


def main():
    copies = {
        "A": {"male": DATA / "copyA-male.csv",
              "female": DATA / "copyA-female.csv",
              "host": "raw.githubusercontent.com/senihberkay/US-Army-ANSUR-II"},
        "B": {"male": DATA / "copyB-male.csv",
              "female": DATA / "copyB-female.csv",
              "host": "raw.githubusercontent.com/hkair/anthropometric-stats"},
    }
    for label, copy in copies.items():
        for sex in ("male", "female"):
            if not copy[sex].exists():
                print(f"MISSING {copy[sex]}")
                return 2

    result = {}
    disagreements = []
    sample_sizes = {}

    for sex in ("male", "female"):
        result[sex] = {}
        for key, (column, unit, purpose) in MEASURES.items():
            per_copy = {}
            for label, copy in copies.items():
                values = sorted(read_column(copy[sex], column))
                per_copy[label] = values
                sample_sizes.setdefault(f"{sex}_{label}", len(values))
            if len(per_copy["A"]) != len(per_copy["B"]):
                disagreements.append(
                    f"{sex}.{key}: sample size A={len(per_copy['A'])} "
                    f"B={len(per_copy['B'])}")
                continue
            entry = {"unit": "m" if unit.endswith("_m") else "kg",
                     "source_column": column,
                     "conversion": unit,
                     "purpose": purpose,
                     "sample_size": len(per_copy["A"]),
                     "percentiles": {}}
            for percentile in PERCENTILES:
                raw_a = percentile_nearest_rank(per_copy["A"], percentile)
                raw_b = percentile_nearest_rank(per_copy["B"], percentile)
                if raw_a != raw_b:
                    disagreements.append(
                        f"{sex}.{key}.p{percentile}: A={raw_a} B={raw_b}")
                    continue
                entry["percentiles"][f"p{percentile}"] = round(
                    convert(raw_a, unit), 6)
            result[sex][key] = entry

    if disagreements:
        print("CROSS-CHECK FAILED - nothing written:")
        for line in disagreements:
            print("  " + line)
        return 1

    document = {
        "schema_version": "ps8-anthropometry-v1.0",
        "dataset_id": "ANSUR-II-2012-PUBLIC",
        "citation": (
            "Gordon, C.C., Blackwell, C.L., Bradtmiller, B., Parham, J.L., "
            "Barrientos, P., Paquette, S.P., Corner, B.D., Carson, J.M., "
            "Venezia, J.C., Rockwell, B.M., Mucher, M., Kristensen, S. "
            "(2014). 2012 Anthropometric Survey of U.S. Army Personnel: "
            "Methods and Summary Statistics. Natick/TR-15/007. U.S. Army "
            "Natick Soldier Research, Development and Engineering Center. "
            "Approved for public release; distribution unlimited."),
        "population_caveat": (
            "This is a survey of U.S. Army personnel in 2012. It is NOT a "
            "general civilian population. Any conclusion drawn for a "
            "civilian workplace inherits this limitation, and the "
            "application must state it rather than hide it."),
        "percentile_method": (
            "nearest-rank, no interpolation: every emitted value is an "
            "actual measurement of an actual subject"),
        "cross_check": {
            "method": ("percentiles computed independently from two "
                       "independently hosted copies of the public release; "
                       "every emitted value had to match exactly"),
            "copies": [
                {"label": label,
                 "host": copy["host"],
                 "male_sha256": sha256_of(copy["male"]),
                 "female_sha256": sha256_of(copy["female"])}
                for label, copy in copies.items()],
            "result": "AGREE",
        },
        "measures": result,
    }

    text = json.dumps(document, indent=2, sort_keys=True)
    OUT.write_text(text, encoding="utf-8")
    print(f"wrote {OUT.name}: {len(text)} bytes")
    print(f"dataset sha256: "
          f"{hashlib.sha256(text.encode('utf-8')).hexdigest().upper()}")
    for sex in ("male", "female"):
        n = result[sex]["stature"]["sample_size"]
        p5 = result[sex]["stature"]["percentiles"]["p5"]
        p95 = result[sex]["stature"]["percentiles"]["p95"]
        pop5 = result[sex]["popliteal_height"]["percentiles"]["p5"]
        print(f"  {sex}: n={n} stature p5={p5} m p95={p95} m, "
              f"popliteal p5={pop5} m")
    return 0


if __name__ == "__main__":
    sys.exit(main())
