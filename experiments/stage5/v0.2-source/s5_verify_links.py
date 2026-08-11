"""Final Stage 5 verification: every relative markdown link resolves, locked
files are unmodified, and nothing was written outside the project directory."""

from __future__ import annotations

from hashlib import sha256
import json
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[2]
STAGE5_DOCS = ROOT / "docs" / "architecture" / "stage-5"
LINK = re.compile(r"\[[^\]]*\]\(([^)]+)\)")

LOCKED_EXPECTED = {
    "docs/charter/FOUNDING-CHARTER.md": "3B6483B467B88D9CB061D252E6B19B2261C7067174BFD189B135713E8901F8D1",
    "docs/charter/EXECUTION-ROADMAP.md": "A369ADAA0C3B1C0B10262153B5B7489638FDCA88D51EC9B710C5099365EC4095",
}


def main() -> int:
    broken, checked = [], 0
    for path in sorted(STAGE5_DOCS.rglob("*.md")):
        text = path.read_text(encoding="utf-8", errors="replace")
        for target in LINK.findall(text):
            if target.startswith(("http://", "https://", "#", "mailto:")):
                continue
            checked += 1
            clean = target.split("#")[0]
            if not clean:
                continue
            resolved = (path.parent / clean).resolve()
            if not resolved.exists():
                broken.append({"in": path.name, "link": target,
                               "resolved": str(resolved)})

    locked = {}
    for relative, expected in LOCKED_EXPECTED.items():
        actual = sha256((ROOT / relative).read_bytes()).hexdigest().upper()
        locked[relative] = {"expected": expected, "actual": actual,
                            "unmodified": actual == expected}

    outside = []
    for path in STAGE5_DOCS.rglob("*"):
        if not str(path.resolve()).lower().startswith(str(ROOT.resolve()).lower()):
            outside.append(str(path))

    document = {
        "links_checked": checked,
        "broken_links": broken,
        "locked_files": locked,
        "locked_files_all_unmodified": all(v["unmodified"] for v in locked.values()),
        "artifacts_outside_project_root": outside,
        "stage5_documents": sorted(str(p.relative_to(STAGE5_DOCS))
                                  for p in STAGE5_DOCS.rglob("*") if p.is_file()),
        "verification_passed": (not broken
                                and all(v["unmodified"] for v in locked.values())
                                and not outside),
    }
    print(json.dumps(document, indent=2, sort_keys=True))
    return 0 if document["verification_passed"] else 1


if __name__ == "__main__":
    raise SystemExit(main())
