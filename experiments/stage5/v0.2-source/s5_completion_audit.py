"""Stage 5 current-baseline completion audit.

This is a release-readiness check, not an owner-approval substitute. It verifies
the v0.2 approval basis, historical notices, and the current source snapshot.
"""

from __future__ import annotations

from hashlib import sha256
import json
from pathlib import Path

import s5_step7_coverage


ROOT = Path(__file__).resolve().parents[2]
STAGE5 = ROOT / "experiments" / "stage5"
DOCS = ROOT / "docs" / "architecture" / "stage-5"
SNAPSHOT = STAGE5 / "v0.2-source"
MANIFEST = SNAPSHOT / "SOURCE-MANIFEST-v0.2.json"
HISTORICAL = (
    "ARCHITECTURE-BASELINE-v0.1.md", "STAGE-5-REVIEW.md", "STAGE-5-PLAN.md",
    "FINDINGS-AND-FAILED-ASSUMPTIONS.md", "TRACEABILITY-MATRIX.md",
    "OPEN-RISK-REGISTER.md", "CONTRACT-CATALOG-v0.1.md",
    "BENCHMARK-QUESTION-LIST.md",
)


def digest(path: Path) -> str:
    return sha256(path.read_bytes()).hexdigest().upper()


def main() -> int:
    coverage = s5_step7_coverage.scan("ARCHITECTURE-BASELINE-v0.2.md")
    coverage_ok = (coverage.get("elements_covered") == len(s5_step7_coverage.STEP7_ELEMENTS)
                   and coverage.get("situations_covered") == len(s5_step7_coverage.STEP7_SITUATIONS))
    notice_missing = []
    for name in HISTORICAL:
        head = (DOCS / name).read_text(encoding="utf-8", errors="replace")[:1200].lower()
        if "superseded for approval" not in head or "v0.2" not in head:
            notice_missing.append(name)
    custody = DOCS / "STAGE-5-V0.1-CUSTODY-STATUS.md"
    custody_text = custody.read_text(encoding="utf-8", errors="replace").lower() if custody.exists() else ""
    custody_ok = ("original stage 5 v0.1 python source set is absent" in custody_text
                  and "cannot be replayed" in custody_text)
    snapshot = {"manifest_present": MANIFEST.exists(), "missing": [], "unexpected": [], "changed": []}
    if MANIFEST.exists():
        expected = json.loads(MANIFEST.read_text(encoding="utf-8")).get("files", {})
        current = {p.name: digest(p) for p in sorted(STAGE5.glob("s5_*.py"))}
        snapshot["missing"] = sorted(set(expected) - set(current))
        snapshot["unexpected"] = sorted(set(current) - set(expected))
        snapshot["changed"] = sorted(name for name in set(expected) & set(current)
                                     if expected[name] != current[name])
    snapshot_ok = (snapshot["manifest_present"] and not snapshot["missing"]
                   and not snapshot["unexpected"] and not snapshot["changed"])
    checks = {
        "C01_current_baseline_has_all_step7_elements_and_situations": coverage_ok,
        "C02_all_eight_v0_1_documents_have_in_file_supersession_notice": not notice_missing,
        "C03_v0_1_nonreproducibility_is_candidly_recorded": custody_ok,
        "C04_current_v0_2_source_matches_immutable_snapshot": snapshot_ok,
    }
    result = {"audit": "stage-5-completion-readiness", "owner_approval_required": True,
              "checks": checks, "all_passed": all(checks.values()), "step7": coverage,
              "historical_notice_missing": notice_missing, "snapshot": snapshot,
              "historical_limitation": "v0.1 source execution remains unreproducible; it is recorded rather than repaired by relabelling v0.2 as v0.1"}
    print(json.dumps(result, indent=2, sort_keys=True))
    return 0 if result["all_passed"] else 1


if __name__ == "__main__":
    raise SystemExit(main())
