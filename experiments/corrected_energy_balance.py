"""Corrective CS-1 v2.0 calculation shared by E4 run 4 and E7 run 2."""

from __future__ import annotations

import csv
import hashlib
import math
import os
from collections import defaultdict


ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ALL_SUBSYSTEMS = os.path.join(
    ROOT, "evidence", "stage-4", "nzertf", "all-subsystems-hour-year1-nist.csv"
)
METADATA = os.path.join(
    ROOT, "evidence", "stage-2", "nzertf", "metadata-year1-nist.csv"
)
ARTICLE = os.path.join(
    ROOT, "evidence", "stage-4",
    "pmc6506832-detailed-energy-model-nzertf-snapshot-2026-08-06.html",
)

EXPECTED = {
    ALL_SUBSYSTEMS: (36858939, "101a6ea26862254a30f2643d177fe2b346990f0f9d2514a7be0be30e19841b68"),
    METADATA: (60697, "03cf13236bdfcc9b2fd1c03d23b6a51d5c1e0bb22bc08271f6e711e565923b04"),
    ARTICLE: (228311, "51ad30f31b7510b7435feaed71da1c8dca9d668ec3104ef17d34a4a3dd1dcb7f"),
}

GROUPS = {
    "lighting": [
        "Load_1stFloorLightsPowerUsage", "Load_2ndFloorLightsPowerUsage",
    ],
    "plug_loads": [
        "Elec_PowerPlugs2ndFloor", "Elec_PowerPlugsAttic", "Elec_PowerPlugsBA1",
        "Elec_PowerPlugsBA2North", "Elec_PowerPlugsBA2South", "Elec_PowerPlugsBR2",
        "Elec_PowerPlugsBR3", "Elec_PowerPlugsBR4", "Elec_PowerPlugsBaseB",
        "Elec_PowerPlugsBaseC", "Elec_PowerPlugsDR", "Elec_PowerPlugsDRB",
        "Elec_PowerPlugsEntryHall", "Elec_PowerPlugsKitPeninsula",
        "Elec_PowerPlugsKitRange", "Elec_PowerPlugsKitSink", "Elec_PowerPlugsLR",
        "Elec_PowerPlugsMBAEast", "Elec_PowerPlugsMBAWest", "Elec_PowerPlugsMBR",
        "Elec_PowerSpare1", "Elec_PowerSpare2", "Elec_PowerSumpPump",
    ],
    "appliances": [
        "Load_ClothesWasherPowerWithStandby", "Load_DryerPowerTotal",
        "Elec_PowerDishwasher", "Elec_PowerGarbageDisposal",
        "Load_MicrowavePowerWithStandby", "Load_OvenPowerTotal",
        "Load_RefrigeratorPowerWithStandby",
    ],
    "heat_pump": ["HVAC_HeatPumpIndoorUnitPower", "HVAC_HeatPumpOutdoorUnitPower"],
    "hrv": ["Elec_PowerHRV"],
    "dhw": ["DHW_HeatPumpWaterHeaterPowerTotal", "Elec_PowerPlugsBaseAHeliodyneHXs"],
    "pv": ["Elec_PowerPV1of2", "Elec_PowerPV2of2"],
}

WITNESSES = {
    "lighting": 435.0,
    "plug_loads": 2440.0,
    "appliances": 1867.0,
    "heat_pump": 6241.0,
    "hrv": 514.0,
    "dhw": 1432.0,
    "consumption": 13039.0,
    "pv": 13523.0,
}


def sha256(path: str) -> str:
    h = hashlib.sha256()
    with open(path, "rb") as fh:
        for block in iter(lambda: fh.read(1 << 20), b""):
            h.update(block)
    return h.hexdigest()


def verify_inputs() -> dict:
    result = {}
    for path, (size, digest) in EXPECTED.items():
        result[path] = (
            os.path.isfile(path)
            and os.path.getsize(path) == size
            and sha256(path) == digest
        )
    return result


def _metadata() -> dict:
    with open(METADATA, newline="", encoding="utf-8-sig") as fh:
        return {row[""]: row for row in csv.DictReader(fh)}


def calculate() -> dict:
    verified = verify_inputs()
    if not all(verified.values()):
        return {"ok": False, "reason": "input hash/size failure", "verified": verified}

    meta = _metadata()
    pv_guard = all(
        "other leg is needed" in meta[c]["Description"].lower()
        for c in ("Elec_PowerPV1of2", "Elec_PowerPV2of2")
    )
    channels = [c for members in GROUPS.values() for c in members]
    topology_unique = len(channels) == len(set(channels))

    rows = []
    with open(ALL_SUBSYSTEMS, newline="", encoding="utf-8-sig") as fh:
        reader = csv.DictReader(fh)
        missing_columns = sorted(set(channels) - set(reader.fieldnames or []))
        for row in reader:
            date = row["Timestamp"][:10]
            if "2013-07-01" <= date <= "2014-06-30":
                rows.append(row)
    if missing_columns or len(rows) != 8760:
        return {
            "ok": False, "reason": "coverage failure", "rows": len(rows),
            "missing_columns": missing_columns, "verified": verified,
        }

    month_hour = defaultdict(list)
    month = defaultdict(list)
    for row in rows:
        m, hour = row["Timestamp"][:7], row["Timestamp"][11:13]
        for c in channels:
            raw = (row.get(c) or "").strip()
            if raw:
                value = float(raw)
                month_hour[(c, m, hour)].append(value)
                month[(c, m)].append(value)

    observed = {}
    imputed = {}
    missing = {}
    for name, members in GROUPS.items():
        obs_total = imp_total = 0.0
        missing_count = 0
        for row in rows:
            m, hour = row["Timestamp"][:7], row["Timestamp"][11:13]
            for c in members:
                raw = (row.get(c) or "").strip()
                if raw:
                    value = float(raw)
                    obs_total += value
                    imp_total += value
                else:
                    missing_count += 1
                    candidates = month_hour[(c, m, hour)] or month[(c, m)]
                    if not candidates:
                        return {
                            "ok": False, "reason": "unimputable required sample",
                            "channel": c, "month": m, "verified": verified,
                        }
                    imp_total += sum(candidates) / len(candidates)
        observed[name] = obs_total / 1000.0
        imputed[name] = imp_total / 1000.0
        missing[name] = missing_count

    cons_names = [n for n in GROUPS if n != "pv"]
    cons_obs = sum(observed[n] for n in cons_names)
    cons_imp = sum(imputed[n] for n in cons_names)
    gen_obs, gen_imp = observed["pv"], imputed["pv"]
    balances = [g - c for g in (gen_obs, gen_imp) for c in (cons_obs, cons_imp)]
    expanded_uncertainty = math.sqrt((0.019 * max(cons_obs, cons_imp)) ** 2
                                     + (0.010 * max(gen_obs, gen_imp)) ** 2)
    lo = min(balances) - expanded_uncertainty
    hi = max(balances) + expanded_uncertainty
    verdict = "satisfied" if lo >= 0 else ("violated" if hi < 0 else "undetermined")

    component_deviation = {
        name: abs(imputed[name] - WITNESSES[name]) / WITNESSES[name]
        for name in cons_names
    }
    total_deviation = abs(cons_imp - WITNESSES["consumption"]) / WITNESSES["consumption"]
    pv_deviation = abs(gen_obs - WITNESSES["pv"]) / WITNESSES["pv"]
    acceptance = {
        "hashes": all(verified.values()),
        "rows": len(rows) == 8760,
        "pv_semantics": pv_guard,
        "topology_unique": topology_unique,
        "components_within_5pct": all(v < 0.05 for v in component_deviation.values()),
        "total_within_5pct": total_deviation < 0.05,
        "pv_within_5pct": pv_deviation < 0.05,
    }
    return {
        "ok": all(acceptance.values()),
        "verified": verified,
        "rows": len(rows),
        "pv_guard": pv_guard,
        "topology_unique": topology_unique,
        "observed": observed,
        "imputed": imputed,
        "missing": missing,
        "consumption": (cons_obs, cons_imp),
        "generation": (gen_obs, gen_imp),
        "balance_interval": (lo, hi),
        "expanded_uncertainty": expanded_uncertainty,
        "verdict": verdict,
        "component_deviation": component_deviation,
        "total_deviation": total_deviation,
        "pv_deviation": pv_deviation,
        "acceptance": acceptance,
    }
