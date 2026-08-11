"""Stage 5 step 3+4 — evidence ledger and failed-assumptions register.

Every finding declares the file it comes from and a VERBATIM quote. The ledger
verifies the quote actually appears in that file (whitespace-normalized, to
survive markdown line wrapping). A finding whose quote cannot be located is
reported INVALID and fails the run, so a citation cannot be invented.

Nothing here is hardcoded to pass: the verification reads the retained Stage 1-4
documents on disk at run time.
"""

from __future__ import annotations

from dataclasses import dataclass, field
from pathlib import Path
import re
from typing import Optional


ROOT = Path(__file__).resolve().parents[2]

CLASSIFICATIONS = ("confirmed", "refuted", "underdetermined", "open-risk")


@dataclass(frozen=True)
class Citation:
    source_file: str
    quote: str


@dataclass(frozen=True)
class Finding:
    id: str
    statement: str
    classification: str
    citations: tuple
    scenario_boundary: str
    architectural_consequence: str
    contracts_affected: tuple
    owner_judgment_required: bool
    # failed-assumption register fields (step 4); empty for non-refuted findings
    original_assumption: str = ""
    failure_mechanism: str = ""
    replacement_rule: str = ""
    remaining_limitation: str = ""

    def __post_init__(self):
        if self.classification not in CLASSIFICATIONS:
            raise ValueError("unknown classification: %s" % self.classification)
        if not self.citations:
            raise ValueError("finding %s has no citation" % self.id)


def normalize(text: str) -> str:
    return re.sub(r"\s+", " ", text).strip()


_CACHE = {}


def load(relative: str) -> Optional[str]:
    if relative not in _CACHE:
        path = ROOT / relative
        if not path.exists():
            _CACHE[relative] = None
        else:
            _CACHE[relative] = normalize(path.read_text(encoding="utf-8", errors="replace"))
    return _CACHE[relative]


def verify_citation(citation: Citation) -> dict:
    haystack = load(citation.source_file)
    if haystack is None:
        return {"source_file": citation.source_file, "file_present": False,
                "quote_found": False, "reason": "cited file does not exist"}
    needle = normalize(citation.quote)
    found = needle in haystack
    return {"source_file": citation.source_file, "file_present": True,
            "quote_found": found,
            "quote": citation.quote[:90],
            "reason": "quote located verbatim" if found
                      else "quote NOT found in the cited file"}


# --------------------------------------------------------------------------
# the ledger
# --------------------------------------------------------------------------

OWNER_REVIEW = "docs/experiments/STAGE-4-FINAL-OWNER-REVIEW.md"

FINDINGS = (
    # ---------------- confirmed ----------------
    Finding(
        "CF-01", "Status must be several separate dimensions, not one field",
        "confirmed",
        (Citation(OWNER_REVIEW, "multi-dimensional status"),
         Citation("docs/experiments/runs/E3-RUN-3.md",
                  "a singular-status interpretation is insufficient for this fixture")),
        "one CPython record that is simultaneously measured and disputed",
        "The record store keeps lifecycle, evidence, evaluation verdict, dispute and "
        "reconciliation as independent dimensions; no component may collapse them.",
        ("C03", "C05"), False),
    Finding(
        "CF-02", "Conflicting witnesses are preserved, never silently resolved",
        "confirmed",
        (Citation(OWNER_REVIEW, "preservation of conflicting witnesses"),),
        "two equal-authority observed claims about one subject",
        "Projection returns a conflict set when no relation authorizes selection.",
        ("C04", "C05"), False),
    Finding(
        "CF-03", "Identity and history survive revision; past belief is reconstructable",
        "confirmed",
        (Citation(OWNER_REVIEW, "bitemporal identity/history"),),
        "Machine-17 planned/authorized/observed with a late correction",
        "Every current-state answer declares valid time, known-at time and layer.",
        ("C04",), False),
    Finding(
        "CF-04", "Impact accounting is relative to a recorded graph version",
        "confirmed",
        (Citation(OWNER_REVIEW, "graph-relative impact accounting"),),
        "bolt dependency fixture over a declared edge-kind set",
        "Impact results carry graph version, boundary and suppression counts.",
        ("C06",), False),
    Finding(
        "CF-05", "Authority gates must be qualified, not merely present",
        "confirmed",
        (Citation(OWNER_REVIEW, "qualified authority gates"),),
        "release gate requiring both impact assessment and an authority grant",
        "Authority is a structured, scoped, time-bounded record.",
        ("C08", "C09"), False),
    Finding(
        "CF-06", "Formula execution admits only a complete term set and finite quantities",
        "confirmed",
        (Citation(OWNER_REVIEW, "exact formula-term and finite-quantity admission"),),
        "general thrust equation with a versioned term registry",
        "Capability execution gates on the source/version term registry before running.",
        ("C11",), False),
    Finding(
        "CF-07", "The producer of a result may not evaluate it",
        "confirmed",
        (Citation(OWNER_REVIEW, "producer/evaluator separation"),
         Citation("docs/experiments/runs/E7-RUN-2.md", "Self-evaluation is blocked")),
        "capability execution with an independent evaluator applying a versioned rule",
        "Execution and evaluation are separate identities with separate authority.",
        ("C11", "C12"), False),
    Finding(
        "CF-08", "Correction appends; it never deletes historical knowledge",
        "confirmed",
        (Citation(OWNER_REVIEW, "append-only correction history"),),
        "record revision and late correction fixtures",
        "All stores are append-only; correction creates a new record plus a relation.",
        ("C03", "C05"), False),
    Finding(
        "CF-09", "A failed execution emits no result and no verdict",
        "confirmed",
        (Citation(OWNER_REVIEW, "failure-without-false-output"),
         Citation("docs/experiments/runs/E7-RUN-2.md",
                  "A failed execution produces")),
        "dimensional-input failure and missing-required-term refusals",
        "Refusal is an explicit typed outcome; partial truth is never emitted.",
        ("C11", "C12"), False),

    # ---------------- refuted / failed assumptions ----------------
    Finding(
        "FA-01", "Charter H4's single status field is sufficient",
        "refuted",
        (Citation(OWNER_REVIEW, "Charter H4's single-field formulation as sufficient"),
         Citation("docs/experiments/runs/E3-RUN-3.md",
                  "status value therefore loses exactly one of those facts")),
        "one real CPython record simultaneously measured and disputed",
        "Five separate dimensions replace the single field.",
        ("C03", "C05"), True,
        original_assumption="One enumerated status field can carry a record's standing.",
        failure_mechanism="Projecting a simultaneously measured and disputed record onto "
                          "one enum forces one true fact to be discarded.",
        replacement_rule="INV-02 separate dimensions; no component collapses them.",
        remaining_limitation="The replacement dimensions are not proven universally "
                             "complete; only that one field is insufficient."),
    Finding(
        "FA-02", "The latest record automatically wins",
        "refuted",
        (Citation(OWNER_REVIEW, "implicit latest-wins"),),
        "two incompatible claims at different valid times with no relation between them",
        "Current state requires an explicit relation naming why one displaces another.",
        ("C04",), False,
        original_assumption="A later valid time or record time means the later claim is current.",
        failure_mechanism="Ordering by time silently converts disagreement into a decision; "
                          "'the machine moved' becomes indistinguishable from "
                          "'two witnesses disagree'.",
        replacement_rule="INV-13 selection must cite a transition/revision/correction/"
                         "supersession relation, else the answer is a conflict set.",
        remaining_limitation="Relations must be asserted by a party; the architecture "
                             "cannot infer that a physical move happened."),
    Finding(
        "FA-03", "Missing data or a generic measured zero establishes absence",
        "refuted",
        (Citation(OWNER_REVIEW, "weak presence rules"),),
        "a temperature reading of 0 C used to conclude the subject was absent",
        "Presence needs the measured property plus a declared bearing rule; missing "
        "yields unknown.",
        ("C03", "C15"), False,
        original_assumption="A zero reading, or the absence of a sample, means the subject "
                            "is not there.",
        failure_mechanism="Zero of an arbitrary property is not absence of the subject, and "
                          "an unobserved interval carries no information at all.",
        replacement_rule="INV-07 missing is not zero; absence requires a declared "
                         "property-to-presence bearing rule.",
        remaining_limitation="Real sensors may not declare a bearing rule; that is an "
                             "ingestion obligation, not a solved problem."),
    Finding(
        "FA-04", "Dimensional consistency detects every missing formula term",
        "refuted",
        (Citation(OWNER_REVIEW,
                  "dimensional checking as a detector of missing same-dimension terms"),),
        "full thrust equation versus the pressure-omitted equation",
        "Term completeness needs a versioned source term registry; dimensions remain "
        "necessary for unit errors but are not sufficient.",
        ("C11",), False,
        original_assumption="If the result has the right dimensions, no term is missing.",
        failure_mechanism="Both the complete and the truncated equation evaluate to force "
                          "(M L T^-2), so a dimension check cannot discriminate them.",
        replacement_rule="INV-16 execution gates on the term registry before calculating.",
        remaining_limitation="The registry is only as complete as the recorded source "
                             "equation; it cannot know physics the source omitted."),
    Finding(
        "FA-05", "A declared simplifying assumption may replace contradictory inputs",
        "refuted",
        (Citation(OWNER_REVIEW, "undeclared equal-flow simplification"),),
        "equal-mass-flow assumption against supplied unequal mass flows",
        "An assumption that contradicts supplied evidence is an explicit conflict "
        "requiring an authorized resolution before execution.",
        ("C11",), False,
        original_assumption="Declaring an assumption entitles the capability to apply it.",
        failure_mechanism="Overwriting a supplied input silently produced a 1,512 N error "
                          "while every declared field still looked consistent.",
        replacement_rule="INV-14 assumption/evidence conflict must be surfaced and "
                         "resolved by a recorded authorized decision.",
        remaining_limitation="The architecture records who resolved the conflict; it "
                             "cannot judge whether the resolution was technically right."),
    Finding(
        "FA-06", "A partially completed checklist may release",
        "refuted",
        (Citation(OWNER_REVIEW, "partial-checklist release"),),
        "a washer-clearance pass reported as whole-assembly release",
        "Release requires every required criterion to hold a disposition or an "
        "authorized waiver; anything less is undetermined.",
        ("C08",), False,
        original_assumption="If the conditions that were checked pass, the item may be released.",
        failure_mechanism="One satisfied condition was reported as the whole gate while six "
                          "required criteria were never evaluated.",
        replacement_rule="INV-11 accepted change is not a released configuration; release "
                         "enumerates its required criteria.",
        remaining_limitation="The criteria registry is declared; the architecture cannot "
                             "prove it lists every real-world release requirement."),
    Finding(
        "FA-07", "A non-empty authority field means qualified authority",
        "refuted",
        (Citation(OWNER_REVIEW, "empty/field-only authority"),),
        "blank proposals and empty checklists reaching release",
        "Authority must be a structured, scoped, time-bounded, validated record.",
        ("C09", "C08"), False,
        original_assumption="Presence of a value in the authority field is sufficient.",
        failure_mechanism="A blank or merely-present field satisfied a truthiness test and "
                          "released governed state.",
        replacement_rule="INV-04 authority is scoped and time-bounded; INV-15 no truthiness.",
        remaining_limitation="Validity of the grant itself is an organizational fact the "
                             "architecture records but cannot verify."),
    Finding(
        "FA-08", "A capability may grade its own output",
        "refuted",
        (Citation(OWNER_REVIEW, "producer/evaluator separation"),
         Citation("docs/experiments/runs/E7-RUN-2.md", "Self-evaluation is blocked")),
        "self-comparison approving a result an independent oracle rejected",
        "Execution and evaluation identities are disjoint and enforced.",
        ("C11", "C12"), False,
        original_assumption="A component that produces a result can confirm the result.",
        failure_mechanism="Comparing an output with itself always agrees, so a wrong "
                          "result passed its own check.",
        replacement_rule="INV-12 no capability evaluates itself.",
        remaining_limitation="Independence is structural; it does not make the evaluator's "
                             "criteria correct."),
    Finding(
        "FA-09", "Passing authored fixtures proves general design adequacy",
        "refuted",
        (Citation(OWNER_REVIEW,
                  "any inference from a passing authored fixture to general design adequacy"),),
        "every Stage 4 fixture was written by parties who had read the design",
        "The baseline may claim conformance on named scenarios only; adequacy is an "
        "open risk carried into Stage 5.",
        ("ALL",), True,
        original_assumption="If the suite passes, the design is adequate.",
        failure_mechanism="Fixtures drawn from the design's own vocabulary cannot "
                          "distinguish adequacy from having been written to fit.",
        replacement_rule="Adequacy is recorded as an open risk with a design-blind corpus "
                         "as the discriminating future test.",
        remaining_limitation="Unresolved. No Stage 5 activity can close it."),
    Finding(
        "FA-10", "A large synthetic identity list demonstrates representative scale",
        "refuted",
        (Citation("docs/experiments/runs/MATH-PHYSICS-VERIFICATION-REPORT.md",
                  "this is not the Q8 million-order high-fan-out benchmark"),),
        "a 100,000-record in-memory list with no dependency graph or propagation",
        "Scale and concurrency are benchmark questions, not architecture claims.",
        ("C16",), False,
        original_assumption="Handling many records demonstrates the system scales.",
        failure_mechanism="The fixture had no dependency graph, no propagation, no "
                          "concurrency and no storage layer, so it measured list iteration.",
        replacement_rule="Scale claims are prohibited in the baseline; they become "
                         "benchmark questions with failure thresholds.",
        remaining_limitation="No scale evidence exists at all today."),
    Finding(
        "FA-11", "A scripted interaction demonstrates real-workspace behaviour",
        "refuted",
        (Citation("docs/experiments/runs/E6-RUN-2.md",
                  "No live client or human participant was tested, so H7 remains unproven"),),
        "scripted W interaction over retained content with no participant",
        "The baseline makes no usability, learnability or trust promise.",
        ("C13",), False,
        original_assumption="A scripted interaction exercising the records shows the "
                            "workspace works.",
        failure_mechanism="No person participated, so nothing about human behaviour was "
                          "observed at all.",
        replacement_rule="H7 and all human properties stay classified underdetermined.",
        remaining_limitation="Requires the representative-user protocol and a prototype; "
                             "neither exists."),
    Finding(
        "FA-12", "A complete recorded graph is a complete account of the world",
        "refuted",
        (Citation(OWNER_REVIEW,
                  "graph completeness is recorded-graph-relative, never world-complete"),),
        "dependency closure over a declared edge-kind set",
        "Every completeness statement names its graph version and boundary.",
        ("C06",), False,
        original_assumption="If the graph has no more edges, the analysis is complete.",
        failure_mechanism="A later observation can reveal a physical effect that was never "
                          "an edge, so graph closure never bounded reality.",
        replacement_rule="INV-14 completeness is version- and boundary-relative; a new "
                         "observation may create a discrepancy and a new dependency.",
        remaining_limitation="Unknown dependencies remain unknown until observed."),

    # ---------------- underdetermined ----------------
    Finding(
        "UD-01", "Human usability, intuitiveness, learnability, effort and trust",
        "underdetermined",
        (Citation(OWNER_REVIEW, "usability and intuitiveness"),),
        "no person has used any part of this",
        "No usability promise may appear in the architecture baseline.",
        ("C13",), True),
    Finding(
        "UD-02", "Real-workspace behaviour (H7)",
        "underdetermined",
        (Citation(OWNER_REVIEW, "real-workspace H7"),),
        "scripted records only; no live workspace",
        "Workspace contracts are specified but carry an explicit unproven marker.",
        ("C13",), True),
    Finding(
        "UD-03", "Design adequacy on material selected without reference to the design",
        "underdetermined",
        (Citation(OWNER_REVIEW,
                  "design adequacy on material selected without reference to the design"),),
        "every fixture to date is authored",
        "Carried as the principal open risk of the baseline.",
        ("ALL",), True),
    Finding(
        "UD-04", "Scale, concurrency and storage behaviour",
        "underdetermined",
        (Citation(OWNER_REVIEW, "scale, concurrency, storage"),),
        "no benchmark has been run",
        "Becomes the benchmark-question list; no baseline clause may assume a result.",
        ("C16",), False),
    Finding(
        "UD-05", "Domain certification, airworthiness and exchange",
        "underdetermined",
        (Citation(OWNER_REVIEW, "domain certification, airworthiness and exchange"),),
        "no domain selected; exchange deferred to Stage 7",
        "Explicitly out of scope for the Stage 5 baseline.",
        ("C14",), True),
)


def build_ledger() -> dict:
    rows, invalid = [], []
    for finding in FINDINGS:
        checks = [verify_citation(citation) for citation in finding.citations]
        ok = all(item["quote_found"] for item in checks)
        if not ok:
            invalid.append(finding.id)
        rows.append({
            "id": finding.id,
            "statement": finding.statement,
            "classification": finding.classification,
            "citations": checks,
            "citations_verified": ok,
            "scenario_boundary": finding.scenario_boundary,
            "architectural_consequence": finding.architectural_consequence,
            "contracts_affected": list(finding.contracts_affected),
            "owner_judgment_required": finding.owner_judgment_required,
            "original_assumption": finding.original_assumption,
            "failure_mechanism": finding.failure_mechanism,
            "replacement_rule": finding.replacement_rule,
            "remaining_limitation": finding.remaining_limitation,
        })

    by_class = {}
    for finding in FINDINGS:
        by_class[finding.classification] = by_class.get(finding.classification, 0) + 1

    failed_register = [r for r in rows if r["classification"] == "refuted"]
    incomplete_register = [r["id"] for r in failed_register
                           if not (r["original_assumption"] and r["failure_mechanism"]
                                   and r["replacement_rule"] and r["remaining_limitation"])]

    return {
        "findings": rows,
        "counts_by_classification": {k: by_class[k] for k in sorted(by_class)},
        "total_findings": len(rows),
        "citations_checked": sum(len(r["citations"]) for r in rows),
        "invalid_findings": invalid,
        "failed_assumption_count": len(failed_register),
        "failed_assumptions_missing_fields": incomplete_register,
        "ledger_valid": not invalid and not incomplete_register,
    }


if __name__ == "__main__":
    import json
    print(json.dumps(build_ledger(), indent=2, sort_keys=True))
