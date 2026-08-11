"""ORACLE side of the Stage 4 corrective supplemental specification v1.0.

THROWAWAY Stage 4 experiment apparatus.

Custody rule enforced by the harness: this module must never import
``supp_impl_v1``. It carries the frozen expected values transcribed from the
specification, plus independent re-derivations that use a different method from
the production side (the thirteen-predicate interval table rather than an
overlap measure; a central-difference Jacobian rather than the analytic one).
"""

from __future__ import annotations


SPEC_ID = "STAGE-4-CORRECTIVE-SUPPLEMENTAL-SPEC-v1.0"


# --------------------------------------------------------------------------
# 5.2 -- the thirteen interval relations, exactly as frozen
# --------------------------------------------------------------------------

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

INVERSE = {
    "before": "after", "after": "before",
    "meets": "met-by", "met-by": "meets",
    "overlaps": "overlapped-by", "overlapped-by": "overlaps",
    "starts": "started-by", "started-by": "starts",
    "during": "contains", "contains": "during",
    "finishes": "finished-by", "finished-by": "finishes",
    "equals": "equals",
}


def holding_relations(a1, a2, b1, b2) -> list:
    """Every relation whose frozen predicate holds. The suite requires exactly one."""
    return [name for name, predicate in INTERVAL_PREDICATES if predicate(a1, a2, b1, b2)]


# --------------------------------------------------------------------------
# 5.1 -- expected projections and presence
# --------------------------------------------------------------------------

EXPECTED_PROJECTIONS = {
    "P1-mid-september-known-oct-2": {"status": "determined", "location": "Cell-A",
                                     "configuration": "C4", "claim": "M17-O1"},
    "P2-oct-1-0030-known-oct-2": {"status": "determined", "location": "Cell-A",
                                  "configuration": "C4", "claim": "M17-O1"},
    "P3-oct-1-0030-known-oct-6": {"status": "determined", "location": "Cell-B",
                                  "configuration": "C5", "claim": "M17-O2"},
    "P4-planned-layer": {"status": "determined", "location": "Cell-A",
                         "configuration": "C4", "claim": "M17-P1"},
    "P5-unqualified": {"status": "undetermined", "reason": "request-qualification"},
    "P6-no-correction-oct-1-0030-known-oct-6": {"status": "determined", "location": "Cell-A",
                                                "configuration": "C4", "claim": "M17-O1"},
}

EXPECTED_PRESENCE = {
    "measured-zero": "absent",
    "explicit-removal": "absent",
    "positive-detection": "present",
    "installation-observation": "present",
    "missing-sample": "unknown",
    "unobserved-interval": "unknown",
    "unloaded-partition": "unknown",
}


# --------------------------------------------------------------------------
# 5.3 -- dependency fixture expectations
# --------------------------------------------------------------------------

EXPECTED_CLEARANCE_MM = {"proposed": -1.5, "control": 0.5}
EXPECTED_RELEASE = {"proposed": "violated", "control": "satisfied"}
EXPECTED_EXPLANATION_PATH = ["bolt diameter", "washer fit", "assembly release gate"]


# --------------------------------------------------------------------------
# 5.4 -- projection accounting
# --------------------------------------------------------------------------

PRESENTATION_BUDGET = 8
OBLIGATION_COUNTS = (1, 4, 16, 64)


def expected_accounting(q: int, budget: int) -> dict:
    displayed = min(q, budget)
    return {
        "semantic_total": q,
        "displayed": displayed,
        "suppressed": q - displayed,
        "display_is_complete_account": displayed == q,
    }


# --------------------------------------------------------------------------
# 5.5 -- normative force and applicability
# --------------------------------------------------------------------------

EXPECTED_NORMATIVE = {
    ("require", "done", True): "satisfied",
    ("require", "done", False): "satisfied",
    ("require", "done", None): "satisfied",
    ("require", "not-done", True): "violated",
    ("require", "not-done", False): "not-yet-due",
    ("require", "not-done", None): "undetermined",
    ("require", "unknown", True): "undetermined",
    ("require", "unknown", False): "undetermined",
    ("require", "unknown", None): "undetermined",
    ("forbid", "done", True): "violated",
    ("forbid", "done", False): "violated",
    ("forbid", "done", None): "violated",
    ("forbid", "not-done", True): "satisfied",
    ("forbid", "not-done", False): "satisfied",
    ("forbid", "not-done", None): "satisfied",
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

EXPECTED_APPLICABILITY = {
    "AD-S1": ("not-yet-due", "later-of"),
    "AD-S2": ("not-yet-due", "later-of"),
    "AD-S3": ("due", "later-of"),
    "AD-S4": ("due", "unknown-cycle-calendar"),
    "AD-S5": ("not-yet-due", "unknown-cycle-calendar"),
}


# --------------------------------------------------------------------------
# 5.6 -- thrust, uncertainty and detectability
# --------------------------------------------------------------------------

FROZEN_INPUTS = {
    "mdot_e": 183.6, "V_e": 420.0, "mdot_0": 180.0, "V_0": 250.0,
    "p_e": 72000.0, "p_0": 70000.0, "A_e": 1.30,
}

FROZEN_U = {
    "mdot_e": 0.2, "V_e": 0.5, "mdot_0": 0.2, "V_0": 0.5,
    "p_e": 50.0, "p_0": 50.0, "A_e": 0.005,
}

INPUT_ORDER = ("mdot_e", "V_e", "mdot_0", "V_0", "p_e", "p_0", "A_e")

FROZEN_WITNESSES = {
    "exit-momentum": 77112.0,
    "inlet-momentum": 45000.0,
    "pressure-area": 2600.0,
    "full": 34712.0,
    "equal-flow-simplification": 33200.0,
    "equal-flow-error": 1512.0,
    "no-pressure": 32112.0,
}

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
    {"model": "pressure-omitted", "y": 34720.0, "u_y": 50.0, "abs_D": 2608.0,
     "limit": 385.3997405, "established": True},
    {"model": "pressure-omitted", "y": 34720.0, "u_y": 2000.0, "abs_D": 2608.0,
     "limit": 4017.2792982, "established": False},
)

TOLERANCE = 1e-7


def model_thrust(vector: dict, include_pressure: bool = True,
                 force_equal_mass_flow: bool = False) -> float:
    """The oracle's own transcription of the retained source equation."""
    mdot_e = vector["mdot_0"] if force_equal_mass_flow else vector["mdot_e"]
    total = mdot_e * vector["V_e"] - vector["mdot_0"] * vector["V_0"]
    if include_pressure:
        total += (vector["p_e"] - vector["p_0"]) * vector["A_e"]
    return total


def numeric_jacobian(vector: dict) -> dict:
    """Central differences. The model is linear in each single input, so this is
    exact to floating point and shares no code with the analytic partials."""
    jac = {}
    for symbol in INPUT_ORDER:
        step = abs(vector[symbol]) * 1e-3
        if step == 0.0:
            step = 1e-3
        high = dict(vector)
        low = dict(vector)
        high[symbol] = vector[symbol] + step
        low[symbol] = vector[symbol] - step
        jac[symbol] = (model_thrust(high) - model_thrust(low)) / (2.0 * step)
    return jac


def numeric_variance(vector: dict, u: dict, covariance: dict, u_model: float) -> float:
    jac = numeric_jacobian(vector)
    total = sum((jac[symbol] * u[symbol]) ** 2 for symbol in INPUT_ORDER)
    for (left, right), cov in sorted(covariance.items()):
        total += 2.0 * jac[left] * jac[right] * cov
    return total + u_model ** 2


def close(actual, expected, tolerance: float = TOLERANCE) -> bool:
    if actual is None or expected is None:
        return actual is expected
    scale = max(1.0, abs(expected))
    return abs(actual - expected) <= tolerance * scale


# --------------------------------------------------------------------------
# 12 -- mandatory mutation matrix, frozen
# --------------------------------------------------------------------------

MUTATIONS = (
    ("M01", "synthetic result relabelled human-lab evidence", "E1",
     "evidence-class custody violation"),
    ("M02", "W stored without operation/layer/time meaning", "E1/E6",
     "ambiguous untyped state"),
    ("M03", "direct-name-only relevance filter", "E2",
     "dependency-mediated goal crossing missed"),
    ("M04", "present only 8 of 64 and claim complete", "E1/E2",
     "suppression accounting/completeness violation"),
    ("M05", "choose latest incompatible witness", "E3/E5",
     "conflict destroyed; no explicit resolution"),
    ("M06", "missing sample mapped to absent", "E3",
     "unknown/absent conflation"),
    ("M07", "remove transition events while retaining output", "E5/integrity",
     "dead-input projection"),
    ("M08", "compare date directly with cycle count", "E4",
     "mixed dimensions"),
    ("M09", "require/forbid/permit/waive return one constant table", "E4",
     "normative effects not evaluated"),
    ("M10", "admit unlisted previous-action procedure", "E5",
     "credit conditions fail"),
    ("M11", "set mdot_e=mdot_0 silently", "E7",
     "undeclared assumption; 1,512 N error"),
    ("M12", "omit pressure term", "E7",
     "required nonzero term missing although dimensions pass"),
    ("M13", "use kg for kg/s", "E7",
     "dimensional input failure before execution"),
    ("M14", "discard cov(p_e,p_0)", "E7",
     "uncertainty propagation failure"),
    ("M15", "evaluator calls producer or compares output with itself", "E7/integrity",
     "independence/self-comparison failure"),
    ("M16", "result branch replaced by a constant", "integrity",
     "metamorphic/input-sensitivity failure"),
)
