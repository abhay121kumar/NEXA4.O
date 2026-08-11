"""ORACLE side, v1.1. Must never import `supp_impl_v1_1`.

Carries the frozen expected values plus independent re-derivations that use a
different method from the production side (a thirteen-predicate interval table
rather than an overlap measure; a central-difference Jacobian rather than the
analytic partials). Expectations for the corrected rules are transcribed from
the v1.1 required-corrections document.
"""

from __future__ import annotations


SPEC_ID = "STAGE-4-CORRECTIVE-SUPPLEMENTAL-v1.1"
TOLERANCE = 1e-7


# ---------------------------------------------------------------- intervals

INTERVAL_PREDICATES = (
    ("before", lambda a1, a2, b1, b2: a2 < b1),
    ("meets", lambda a1, a2, b1, b2: a2 == b1),
    ("overlaps", lambda a1, a2, b1, b2: a1 < b1 < a2 < b2),
    ("starts", lambda a1, a2, b1, b2: a1 == b1 and a2 < b2),
    ("during", lambda a1, a2, b1, b2: b1 < a1 and a2 < b2),
    ("finishes", lambda a1, a2, b1, b2: b1 < a1 and a2 == b2),
    ("equals", lambda a1, a2, b1, b2: a1 == b1 and a2 == b2),
    ("finished-by", lambda a1, a2, b1, b2: a1 < b1 and a2 == b2),
    ("contains", lambda a1, a2, b1, b2: a1 < b1 and b2 < a2),
    ("started-by", lambda a1, a2, b1, b2: a1 == b1 and b2 < a2),
    ("overlapped-by", lambda a1, a2, b1, b2: b1 < a1 < b2 < a2),
    ("met-by", lambda a1, a2, b1, b2: a1 == b2),
    ("after", lambda a1, a2, b1, b2: a1 > b2),
)


def holding_relations(a1, a2, b1, b2) -> list:
    return [name for name, predicate in INTERVAL_PREDICATES if predicate(a1, a2, b1, b2)]


# ---------------------------------------------------------------- thrust

FROZEN_INPUTS = {"mdot_e": 183.6, "V_e": 420.0, "mdot_0": 180.0, "V_0": 250.0,
                 "p_e": 72000.0, "p_0": 70000.0, "A_e": 1.30}
FROZEN_U = {"mdot_e": 0.2, "V_e": 0.5, "mdot_0": 0.2, "V_0": 0.5,
            "p_e": 50.0, "p_0": 50.0, "A_e": 0.005}
INPUT_ORDER = ("mdot_e", "V_e", "mdot_0", "V_0", "p_e", "p_0", "A_e")

FROZEN_WITNESSES = {"exit-momentum": 77112.0, "inlet-momentum": 45000.0,
                    "pressure-area": 2600.0, "full": 34712.0,
                    "equal-flow-simplification": 33200.0, "equal-flow-error": 1512.0,
                    "no-pressure": 32112.0}

FROZEN_VARIANCE_INDEPENDENT_N2 = 34633.24
FROZEN_U_F_N = 186.1000806
FROZEN_EXPANDED_K2_N = 372.2001612
FROZEN_COV_PE_P0 = 2000.0
FROZEN_CROSS_TERM_N2 = -6760.0
FROZEN_VARIANCE_WITH_COV_N2 = 27873.24
FROZEN_U_F_WITH_COV_N = 166.9528077

FROZEN_DISCREPANCY_ROWS = (
    {"model": "full", "y": 34720.0, "u_y": 50.0, "abs_D": 8.0,
     "limit": 385.3997405, "established": False},
    {"model": "pressure-omitted-hypothetical", "y": 34720.0, "u_y": 50.0, "abs_D": 2608.0,
     "limit": 385.3997405, "established": True},
    {"model": "pressure-omitted-hypothetical", "y": 34720.0, "u_y": 2000.0, "abs_D": 2608.0,
     "limit": 4017.2792982, "established": False},
)


def model_thrust(vector: dict, include_pressure: bool = True,
                 force_equal_mass_flow: bool = False) -> float:
    mdot_e = vector["mdot_0"] if force_equal_mass_flow else vector["mdot_e"]
    total = mdot_e * vector["V_e"] - vector["mdot_0"] * vector["V_0"]
    if include_pressure:
        total += (vector["p_e"] - vector["p_0"]) * vector["A_e"]
    return total


def numeric_jacobian(vector: dict) -> dict:
    jac = {}
    for symbol in INPUT_ORDER:
        step = abs(vector[symbol]) * 1e-3 or 1e-3
        high, low = dict(vector), dict(vector)
        high[symbol] = vector[symbol] + step
        low[symbol] = vector[symbol] - step
        jac[symbol] = (model_thrust(high) - model_thrust(low)) / (2.0 * step)
    return jac


def numeric_variance(vector: dict, u: dict, covariance: dict, u_model: float) -> float:
    jac = numeric_jacobian(vector)
    total = sum((jac[s] * u[s]) ** 2 for s in INPUT_ORDER)
    for (left, right), cov in sorted(covariance.items()):
        total += 2.0 * jac[left] * jac[right] * cov
    return total + u_model ** 2


def close(actual, expected, tolerance: float = TOLERANCE) -> bool:
    if actual is None or expected is None:
        return actual is expected
    return abs(actual - expected) <= tolerance * max(1.0, abs(expected))


# ---------------------------------------------------------------- corrected rules

EXPECTED_APPLICABILITY = {
    "AD-S1": ("not-yet-due", "later-of"), "AD-S2": ("not-yet-due", "later-of"),
    "AD-S3": ("due", "later-of"), "AD-S4": ("due", "unknown-cycle-calendar"),
    "AD-S5": ("not-yet-due", "unknown-cycle-calendar"),
    "AD-SWAP": ("invalid", None),
}

EXPECTED_NORMATIVE = {
    ("require", "done", True): "satisfied", ("require", "done", False): "satisfied",
    ("require", "done", None): "satisfied", ("require", "not-done", True): "violated",
    ("require", "not-done", False): "not-yet-due",
    ("require", "not-done", None): "undetermined",
    ("require", "unknown", True): "undetermined",
    ("require", "unknown", False): "undetermined",
    ("require", "unknown", None): "undetermined",
    ("forbid", "done", True): "violated", ("forbid", "done", False): "violated",
    ("forbid", "done", None): "violated", ("forbid", "not-done", True): "satisfied",
    ("forbid", "not-done", False): "satisfied", ("forbid", "not-done", None): "satisfied",
    ("forbid", "unknown", True): "undetermined",
    ("forbid", "unknown", False): "undetermined",
    ("forbid", "unknown", None): "undetermined",
    ("permit", "done", True): "within-allowance",
    ("permit", "done", False): "within-allowance",
    ("permit", "done", None): "within-allowance",
    ("permit", "not-done", True): "allowance-unused",
    ("permit", "not-done", False): "allowance-unused",
    ("permit", "not-done", None): "allowance-unused",
    ("permit", "unknown", True): "undetermined",
    ("permit", "unknown", False): "undetermined",
    ("permit", "unknown", None): "undetermined",
}

EXPECTED_WAIVE = {
    (True, True): ("target-obligation-suspended-in-scope", True),
    (True, False): ("no-effect", False),
    (False, True): ("no-effect", False),
    (False, False): ("no-effect", False),
}

# credit clause entries expected from the retained AD 2018-10-11 text
EXPECTED_CLAUSE_ENTRIES = (
    ("CFM56-7B S/B 72-1019", None, "March 24, 2017"),
    ("CFM56-7B S/B 72-1019", "1", "June 13, 2017"),
    ("CFM56-7B S/B 72-1024", None, "July 26, 2017"),
    ("CFM56-7B S/B 72-1033", None, "April 20, 2018"),
)

EXPECTED_PRESENCE = {
    "temperature-zero-no-bearing": "unknown",
    "detection-count-zero-bears": "absent",
    "detection-count-nonzero-bears": "present",
    "explicit-absence": "absent",
    "explicit-presence": "present",
    "missing-sample": "unknown",
    "unloaded-partition": "unknown",
}

PRESENTATION_BUDGET = 8
OBLIGATION_COUNTS = (1, 4, 16, 64)


def expected_accounting(q: int, budget: int) -> dict:
    displayed = min(q, budget)
    return {"semantic_total": q, "displayed": displayed, "suppressed": q - displayed,
            "display_is_complete_account": displayed == q}


# ---------------------------------------------------------------- review regressions

REVIEW_REGRESSIONS = (
    ("R02", "source-entry records were defined but never linked",
     "a constructed SourceEntry resolves to its assertion in both directions"),
    ("R03", "propose-change in a committed mode wrote governed state",
     "no operation in any mode writes state directly"),
    ("R04", "ThresholdEvent.unit was stored but never evaluated",
     "a kind/unit mismatch is invalid before applicability is evaluated"),
    ("R05", "a bulletin paired with another bulletin's date was admitted",
     "credit requires a single structured (procedure, revision, date) match"),
    ("R06", "a formula missing a required term still executed and emitted a result",
     "a missing required term blocks execution: no result, no verdict"),
    ("R07", "a declared assumption silently overwrote contradictory inputs",
     "the conflict is returned and needs an authorized resolution"),
    ("R08", "a measured zero of any property was read as subject absence",
     "presence needs the measured property and a declared bearing rule"),
    ("R09", "incompatible claims at different valid times silently selected the later",
     "selection requires an explicit relation, which is named in the answer"),
    ("R10", "a washer-only pass reported whole-assembly release as unblocked",
     "the condition verdict is scoped; whole release stays undetermined"),
    ("R11", "the runner checked one exit code and neither stderr stream",
     "both exit codes and both stderr streams are gated over raw bytes"),
)
