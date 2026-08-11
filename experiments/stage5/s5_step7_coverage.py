"""Does the CURRENT review basis contain everything Stage 5 step 7 requires?

Step 7 lists eleven elements the architecture note must define, plus seven
situations it must still work for. This checks v0.1 (superseded) and v0.2
(current basis) for each, so the gap is measured rather than asserted.
"""

from __future__ import annotations

import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
DOCS = ROOT / "docs" / "architecture" / "stage-5"

STEP7_ELEMENTS = {
    "component boundaries": ("boundar",),
    "responsibilities owned by each component": ("R01", "R07", "R15"),
    "information each component may read": ("may read", "reads"),
    "records each component may propose or append": ("may append", "propose or append",
                                                     "appends"),
    "operations it must never perform": ("must never", "may not"),
    "trust and authority boundaries": ("trust boundar", "authority boundar"),
    "synchronous versus asynchronous": ("synchronous", "asynchron"),
    "failure containment": ("failure containment",),
    "replay and recovery boundaries": ("replay",),
    "which capabilities are replaceable": ("replaceable",),
    "which concepts remain domain-private": ("domain-private", "domain private"),
}

STEP7_SITUATIONS = {
    "the building case": ("nzertf", "building"),
    "the CPython governance case": ("cpython",),
    "the aircraft supplemental case": ("aircraft", "thrust"),
    "subjects with no physical representation": ("no physical representation",
                                                 "no location", "no geometry"),
    "continuing outcomes rather than deliverables": ("continuing outcome",),
    "several parties with different authority": ("several parties", "different authority",
                                                 "multi-party"),
    "work performed partly outside the software": ("outside the software",),
}


def scan(name: str) -> dict:
    path = DOCS / name if (DOCS / name).exists() else DOCS / "v0.2" / name
    if not path.exists():
        return {"present": False}
    text = path.read_text(encoding="utf-8", errors="replace").lower()
    elements = {key: any(token.lower() in text for token in tokens)
                for key, tokens in STEP7_ELEMENTS.items()}
    situations = {key: any(token.lower() in text for token in tokens)
                  for key, tokens in STEP7_SITUATIONS.items()}
    return {"present": True, "file": str(path.relative_to(DOCS)),
            "bytes": len(text),
            "elements": elements,
            "elements_covered": sum(elements.values()),
            "elements_missing": sorted(k for k, v in elements.items() if not v),
            "situations": situations,
            "situations_covered": sum(situations.values()),
            "situations_missing": sorted(k for k, v in situations.items() if not v)}


def main() -> int:
    v01 = scan("ARCHITECTURE-BASELINE-v0.1.md")
    v02 = scan("ARCHITECTURE-BASELINE-v0.2.md")
    document = {
        "step7_required_elements": len(STEP7_ELEMENTS),
        "step7_required_situations": len(STEP7_SITUATIONS),
        "v0_1_superseded": v01,
        "v0_2_current_basis": v02,
        "gap": {
            "current_basis_missing_elements": v02.get("elements_missing", []),
            "current_basis_missing_situations": v02.get("situations_missing", []),
            "content_exists_in_superseded_v0_1": {
                "elements": [k for k in v02.get("elements_missing", [])
                             if v01.get("elements", {}).get(k)],
                "situations": [k for k in v02.get("situations_missing", [])
                               if v01.get("situations", {}).get(k)],
            },
        },
    }
    print(json.dumps(document, indent=2, sort_keys=True))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
