"""Stage 5 step 16 — emit the frozen baseline documents FROM the machine result.

Every number in the generated documents is read out of
STAGE-5-MACHINE-RESULT.json. Nothing is transcribed by hand, so the documents
cannot drift from the executed run.
"""

from __future__ import annotations

import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / "docs" / "architecture" / "stage-5" / "v0.2"
RESULT = json.loads((OUT / "STAGE-5-MACHINE-RESULT.json").read_text(encoding="utf-8"))
PACKAGE = json.loads((OUT / "STAGE-5-RUN-PACKAGE.json").read_text(encoding="utf-8"))
FAULTS = json.loads((OUT / "STAGE-5-DETECTION-POWER.json").read_text(encoding="utf-8"))

HEADER = ("**Status:** CORRECTIVE BASELINE v0.2 - Stage 5 open pending owner review\n"
          "**Generated from:** [`STAGE-5-MACHINE-RESULT.json`](STAGE-5-MACHINE-RESULT.json) "
          "(SHA-256 `%s`)\n**Run package:** [`STAGE-5-RUN-PACKAGE.json`]"
          "(STAGE-5-RUN-PACKAGE.json)\n\n"
          "> Every figure in this document is read out of the machine result. It is not "
          "transcribed by hand.\n"
          % PACKAGE["determinism"]["first_sha256"][:32])


def write(name: str, body: str):
    (OUT / name).write_text(body, encoding="utf-8", newline="\n")
    return name


def esc(text) -> str:
    return str(text).replace("|", "\\|").replace("\n", " ")


# ---------------------------------------------------------------- findings
def emit_findings():
    ledger = RESULT["step_03_04_evidence_ledger"]
    rows = ledger["findings"]
    lines = ["# Stage 5 findings and failed-assumptions register", "", HEADER, "",
             "## 1. Ledger summary", "",
             "| Classification | Count |", "|---|---:|"]
    for key, value in sorted(ledger["counts_by_classification"].items()):
        lines.append("| %s | %d |" % (key, value))
    lines += ["| **total findings** | **%d** |" % ledger["total_findings"],
              "| citations verified verbatim | %d |" % ledger["citations_checked"], "",
              "Every finding declares a source file and a verbatim quote. The ledger "
              "locates each quote in the retained file at run time; a finding whose "
              "quote cannot be found fails the run. Invalid findings this run: **%s**."
              % (", ".join(ledger["invalid_findings"]) or "none"), ""]

    lines += ["## 2. Confirmed findings", "",
              "| ID | Finding | Scenario boundary | Architectural consequence | Contracts |",
              "|---|---|---|---|---|"]
    for row in rows:
        if row["classification"] != "confirmed":
            continue
        lines.append("| %s | %s | %s | %s | %s |" % (
            row["id"], esc(row["statement"]), esc(row["scenario_boundary"]),
            esc(row["architectural_consequence"]), ", ".join(row["contracts_affected"])))

    lines += ["", "## 3. Failed-assumptions register (locked roadmap requirement)", "",
              "This register is kept separate from general findings, as the roadmap "
              "requires. Every entry records the original assumption, the falsifying "
              "evidence, the failure mechanism, the replacing architecture rule, and "
              "the limitation that remains.", ""]
    for row in rows:
        if row["classification"] != "refuted":
            continue
        cites = "; ".join("`%s`" % c["source_file"] for c in row["citations"])
        lines += ["### %s - %s" % (row["id"], row["statement"]), "",
                  "- **Original assumption:** %s" % row["original_assumption"],
                  "- **Falsifying evidence:** %s" % cites,
                  "- **Scenario:** %s" % row["scenario_boundary"],
                  "- **Failure mechanism:** %s" % row["failure_mechanism"],
                  "- **Replacement rule:** %s" % row["replacement_rule"],
                  "- **Remaining limitation:** %s" % row["remaining_limitation"],
                  "- **Contracts affected:** %s" % ", ".join(row["contracts_affected"]),
                  "- **Owner judgment required:** %s" % row["owner_judgment_required"], ""]

    lines += ["## 4. Underdetermined findings", "",
              "| ID | Finding | Why it cannot be closed here | Architectural consequence |",
              "|---|---|---|---|"]
    for row in rows:
        if row["classification"] != "underdetermined":
            continue
        lines.append("| %s | %s | %s | %s |" % (
            row["id"], esc(row["statement"]), esc(row["scenario_boundary"]),
            esc(row["architectural_consequence"])))
    lines += ["", "These are **not** failures. Nothing was tested, so nothing may be "
                  "claimed. They are carried into the open-risk register.", ""]
    return write("FINDINGS-AND-FAILED-ASSUMPTIONS-v0.2.md", "\n".join(lines))


# ---------------------------------------------------------------- contracts
def emit_contracts():
    cat = RESULT["step_08_09_contract_catalogue"]
    inv = RESULT["step_10_cross_contract_invariants"]
    sep = RESULT["step_10_separation_constraints"]
    lines = ["# Stage 5 contract catalogue v0.2", "", HEADER, "",
             "Contracts are expressed without reference to any programming language, "
             "database, graph engine, UI engine or product domain.", "",
             "## 1. Cross-contract invariants", "",
             "Stable clause IDs so other contracts can reference them.", "",
             "| ID | Invariant | Traces to |", "|---|---|---|"]
    for item in inv:
        lines.append("| `%s` | %s | %s |" % (item["id"], esc(item["statement"]),
                                             ", ".join(item["evidence"])))

    lines += ["", "## 2. Mandatory separation constraints", "",
              "Responsibilities that may never share a component, each with the "
              "invariant that forbids the merge.", "",
              "| A | B | Invariant | Why |", "|---|---|---|---|"]
    for item in sep:
        lines.append("| %s | %s | `%s` | %s |" % (item["pair"][0], item["pair"][1],
                                                  item["invariant"], esc(item["why"])))

    lines += ["", "## 3. Contract families", "",
              "%d contracts, %d clauses. Every clause carries all 21 template fields; "
              "the constructor rejects a clause missing any of them, so template "
              "compliance is mechanical rather than claimed."
              % (cat["summary"]["contracts"], cat["summary"]["clauses"]), ""]
    for contract in cat["contracts"]:
        lines += ["### %s - %s" % (contract["id"], contract["family"]), "",
                  "**Responsibilities:** %s" % ", ".join(contract["responsibilities"]), ""]
        for clause in contract["clauses"]:
            lines += ["#### `%s` v%s - %s" % (clause["id"], clause["version"],
                                              clause["purpose"]), "",
                      "| Field | Value |", "|---|---|",
                      "| producer -> consumer | %s -> %s |" % (clause["producer"],
                                                               clause["consumer"]),
                      "| accepted inputs | %s |" % esc(", ".join(clause["accepted_inputs"])),
                      "| output records | %s |" % esc(", ".join(clause["output_records"])),
                      "| preconditions | %s |" % esc("; ".join(clause["preconditions"])),
                      "| postconditions | %s |" % esc("; ".join(clause["postconditions"])),
                      "| invariants | %s |" % ", ".join("`%s`" % i for i in clause["invariants"]),
                      "| authority | %s |" % esc(clause["authority_requirements"]),
                      "| provenance | %s |" % esc(clause["provenance_requirements"]),
                      "| valid/record time | %s |" % esc(clause["time_behavior"]),
                      "| identity and revision | %s |" % esc(clause["identity_behavior"]),
                      "| uncertainty / missing data | %s |" % esc(clause["uncertainty_behavior"]),
                      "| failure and refusal | %s |" % esc(clause["failure_behavior"]),
                      "| idempotency and replay | %s |" % esc(clause["idempotency"]),
                      "| concurrency | %s |" % esc(clause["concurrency"]),
                      "| observability | %s |" % esc(clause["observability"]),
                      "| trust boundary | %s |" % esc(clause["trust_boundary"]),
                      "| evidence trace | %s |" % ", ".join(clause["evidence_trace"]),
                      "| open risks | %s |" % (esc("; ".join(clause["open_risks"])) or "none"),
                      "| benchmark dependencies | %s |"
                      % (", ".join(clause["benchmark_dependencies"]) or "none"), ""]
    lines += ["## 4. Universal failure rule", "",
              "An invalid operation returns an explicit refusal or undetermined result. "
              "It never crashes, never emits a partial truth, and never continues "
              "silently. This is `INV-16` and it is exercised by every refusal path in "
              "the walkthroughs and adversarial cases.", ""]
    return write("CONTRACT-CATALOG-v0.2.md", "\n".join(lines))


# ---------------------------------------------------------------- benchmarks
def emit_benchmarks():
    block = RESULT["step_13_benchmark_questions"]
    lines = ["# Stage 5 benchmark-question list", "", HEADER, "",
             "Stage 5 writes the questions. It does not manufacture answers before an "
             "implementation exists. **%d questions, %d of them the mandatory Q8 family.** "
             "Every question carries a numeric failure threshold; the constructor "
             "rejects one that does not."
             % (block["validation"]["total_questions"],
                block["validation"]["mandatory_q8_count"]), ""]
    for question in block["questions"]:
        lines += ["## %s%s" % (question["id"],
                               "  (mandatory Q8)" if question["mandatory_q8"] else ""), "",
                  "**Question:** %s" % question["question"], "",
                  "| Field | Value |", "|---|---|",
                  "| hypothesis | %s |" % esc(question["hypothesis"]),
                  "| workload shape | %s |" % esc(question["workload_shape"]),
                  "| metric | %s |" % esc(question["metric"]),
                  "| **failure threshold** | **%s** |" % esc(question["failure_threshold"]),
                  "| instrumentation | %s |" % esc(question["instrumentation"]),
                  "| applicable contracts | %s |" % ", ".join(question["applicable_contracts"]),
                  "| run when | %s |" % esc(question["run_when"]),
                  "| informs decision | %s |" % esc(question["informs_decision"]), ""]
    return write("BENCHMARK-QUESTION-LIST-v0.2.md", "\n".join(lines))


# ---------------------------------------------------------------- traceability
def emit_traceability():
    matrix = RESULT["step_14_traceability_matrix"]
    lines = ["# Stage 5 clause-level traceability matrix", "", HEADER, "",
             "**%d of %d clauses traced.** Untraced clauses: **%s**."
             % (matrix["traced_clauses"], matrix["total_clauses"],
                ", ".join(matrix["untraced_clauses"]) or "none"), "",
             "Trace tokens are resolved, not assumed. `CF-`/`FA-`/`UD-` tokens must "
             "exist in the evidence ledger with verified citations; `P0-P8` and `H1-H10` "
             "must appear in the locked charter file; `INV-` tokens resolve transitively "
             "through the invariant's own evidence.", "",
             "Charter tokens located in the locked file: %s"
             % ", ".join("`%s`" % t for t in matrix["charter_tokens_found_in_locked_file"]),
             "", "| Clause | Contract | Requirement | Evidence | Classification | Boundary | Open risk |",
             "|---|---|---|---|---|---|---|"]
    for row in matrix["rows"]:
        lines.append("| `%s` | %s | %s | %s | %s | %s | %s |" % (
            row["clause"], row["contract"], esc(row["requirement"]),
            ", ".join(row["evidence"]), esc("; ".join(row["classification"])),
            esc(row["boundary"]), esc("; ".join(row["open_risk"])) or "-"))
    lines += ["", "## Clauses carrying an explicit open risk", "",
              ", ".join("`%s`" % c for c in matrix["clauses_with_open_risk"]) or "none",
              "", "## Clauses with a benchmark dependency", "",
              ", ".join("`%s`" % c for c in matrix["clauses_with_benchmark_dependency"])
              or "none", ""]
    return write("TRACEABILITY-MATRIX-v0.2.md", "\n".join(lines))


# ---------------------------------------------------------------- open risk
def emit_open_risk():
    register = RESULT["step_15_integrity_audit"]["open_risk_register"]
    matrix = RESULT["step_14_traceability_matrix"]
    lines = ["# Stage 5 open-risk register", "", HEADER, "",
             "Every ledger finding is either cited by a contract clause or carried "
             "here. Findings orphaned between the two: **%s**."
             % (", ".join(register["findings_orphaned"]) or "none"), "",
             "## 1. Architecture-wide risks", "",
             "| ID | Risk | Classification | Carried as | Closes when | Owner decision |",
             "|---|---|---|---|---|---|"]
    for row in register["architecture_wide_risks"]:
        lines.append("| %s | %s | %s | %s | %s | %s |" % (
            row["id"], esc(row["risk"]), row["classification"], row["carried_as"],
            esc(row["closes_when"]), row["owner_judgment_required"]))

    lines += ["", "## 2. Clause-level risks", "", "| Clause | Risk |", "|---|---|"]
    for row in register["clause_level_risks"]:
        lines.append("| `%s` | %s |" % (row["clause"], esc("; ".join(row["risks"]))))

    lines += ["", "## 3. The principal open risk", "",
              "**Design adequacy on material selected without reference to the design "
              "(`UD-03`, with `FA-09`).** Every fixture used in Stage 4 and Stage 5 was "
              "authored by parties who had read the design. Conformance therefore "
              "cannot distinguish *the structure is adequate* from *the scenarios were "
              "written to fit it*. No Stage 5 activity can close this. The "
              "discriminating test is a design-blind corpus with pre-registered "
              "expected misfit criteria, which is a new stronger test and not an "
              "outstanding obligation.", ""]
    return write("OPEN-RISK-REGISTER-v0.2.md", "\n".join(lines))


# ---------------------------------------------------------------- plan
def emit_plan():
    opening = RESULT["step_01_opening_record"]
    plan = RESULT["step_02_working_plan"]
    lines = ["# Stage 5 plan", "", HEADER, "",
             "## 1. Opening record", "",
             "Created only on the owner's instruction to start Stage 5.", "",
             "| Item | Value |", "|---|---|",
             "| Stage 4 status | %s |" % opening["stage_4_status"],
             "| Stage 5 purpose | %s |" % opening["stage_5_purpose"],
             "| Completion condition | %s |" % opening["completion_condition"],
             "| Stage 6 status | %s |" % opening["stage_6_status"],
             "| Benchmark policy | %s |" % opening["benchmark_policy"], "",
             "**Stage 5 is architecture and contracts, not production implementation.** "
             "Explicitly excluded: %s." % ", ".join(opening["this_stage_is_not"]), "",
             "## 2. Frozen working plan", "",
             "### Inputs", ""]
    lines += ["- %s" % item for item in plan["inputs"]]
    lines += ["", "### Outputs required", ""]
    lines += ["- %s" % item for item in plan["outputs"]]
    lines += ["", "### Review order", "",
              " -> ".join(plan["review_order"]), "",
              "### Traceability rule", "", plan["traceability_rule"], "",
              "### Acceptance", "", plan["acceptance"], "",
              "### Rejection", "", plan["rejection"], "",
              "### Versioning", "", plan["versioning"], "",
              "### Boundaries that may not be pulled forward", ""]
    lines += ["- %s" % item for item in plan["boundaries_not_pulled_forward"]]
    lines += ["", "## 3. Candidate-design decisions", "",
              "A candidate does not enter the baseline merely because it survived a "
              "test. Each decision carries evidence and a written reason.", "",
              "| Candidate | Decision | Reason | Evidence | Owner decision |",
              "|---|---|---|---|---|"]
    for row in RESULT["step_05_candidate_decisions"]:
        lines.append("| %s | **%s** | %s | %s | %s |" % (
            esc(row["candidate"]), row["decision"], esc(row["reason"]),
            ", ".join(row["evidence"]), row["owner_judgment_required"]))
    lines += ["", "The Charter H4 row is the one to read twice: Stage 5 uses the "
                  "evidence-supported multi-dimensional contract, and does **not** amend "
                  "the charter. The locked file is untouched; any wording change is a "
                  "separate owner governance decision.", ""]
    return write("STAGE-5-PLAN-v0.2.md", "\n".join(lines))


if __name__ == "__main__":
    written = [emit_plan(), emit_findings(), emit_contracts(), emit_benchmarks(),
               emit_traceability(), emit_open_risk()]
    print(json.dumps({"written": written}, indent=2, sort_keys=True))
