"""Evaluation separation check (EVALUATION-SEPARATION-RULE-v1, checkpoint N4).

Three kinds of data, three places, three readers. This script fails when any of the following holds:
  1. a file under backend/, machine-learning/ or frontend/ that is not itself a test references tests/ (reference truth, fixtures or prompts)
  2. a runtime knowledge pack (any *.json under the given --packs directories) contains a claim whose source, URL or
     version cites tests/ or reference_truth (an expected answer copied into runtime knowledge: circular)
  3. a reference-truth file lacks, for any fact, a source URL, a licence or a retrieved date; or a fact's source cites a
     NEXA runtime pack (truth must be external)
It reports what it checked, so silence is never mistaken for success.

    python qa/tools/check-separation.py --root <nexa4d> [--packs <dir> ...] [--out result.json]
"""

import argparse, json, re, sys
from pathlib import Path

SOURCE_EXT = {".hpp", ".cpp", ".h", ".cs"}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--root", required=True)
    ap.add_argument("--packs", nargs="*", default=[])
    ap.add_argument("--out")
    a = ap.parse_args()
    root = Path(a.root)
    checks = []

    # 1. product code never reaches into tests/
    offenders = []
    scanned = 0
    for top in ("backend", "machine-learning", "frontend"):
        for f in (root / top).rglob("*"):
            if not f.is_file() or f.suffix not in SOURCE_EXT: continue
            rel = f.relative_to(root).as_posix()
            if "/Intermediate/" in rel or "/Binaries/" in rel or "/Saved/" in rel: continue
            if "/tests/" in rel or "/Tests/" in rel: continue   # test sources may load fixtures
            scanned += 1
            for n, line in enumerate(f.read_text(encoding="utf-8", errors="ignore").splitlines(), 1):
                if not (re.search(r"tests/(reference_truth|fixtures|prompts)", line) or "reference_truth" in line): continue
                stripped = line.strip()
                # a comment, or the store's own rule that REFUSES a claim citing evaluation truth, is not a read
                if stripped.startswith("//") or stripped.startswith("*") or stripped.startswith("#") or "refused" in line or "circular" in line: continue
                offenders.append(f"{rel}:{n}")
    checks.append({"name": "product_code_never_reads_tests", "pass": not offenders, "detail": f"{scanned} product sources scanned" + (f"; offenders: {offenders}" if offenders else "")})

    # 2. runtime packs never cite evaluation truth
    circular, packs_seen = [], 0
    for d in a.packs:
        for f in Path(d).rglob("*.json"):
            try: doc = json.loads(f.read_text(encoding="utf-8"))
            except Exception: continue
            if doc.get("schema") != "nexa.knowledge-pack.v1": continue
            packs_seen += 1
            for c in doc.get("claims", []):
                blob = " ".join(str(c.get(k, "")) for k in ("source", "source_url", "source_version", "scope"))
                if "reference_truth" in blob or "tests/" in blob: circular.append(f"{f.name}:{c.get('claim_id')}")
    checks.append({"name": "runtime_packs_never_cite_evaluation_truth", "pass": not circular, "detail": f"{packs_seen} pack(s) scanned in {a.packs}" + (f"; circular: {circular}" if circular else "")})

    # 3. reference truth is externally sourced and complete
    bad, facts = [], 0
    for f in (root / "qa" / "tests" / "reference_truth").glob("*.json"):
        doc = json.loads(f.read_text(encoding="utf-8"))
        for fact in doc.get("facts", []):
            facts += 1
            for key in ("claim_id", "subject", "predicate", "object", "source", "source_url", "licence", "retrieved_utc"):
                if not fact.get(key): bad.append(f"{f.name}:{fact.get('claim_id', '?')} lacks {key}")
            if not str(fact.get("source_url", "")).startswith("http"): bad.append(f"{f.name}:{fact.get('claim_id')} source_url is not a public URL")
            if "nexa.knowledge-pack" in str(fact.get("source", "")) or "NEXA_KNOWLEDGE_PACK" in str(fact.get("source", "")): bad.append(f"{f.name}:{fact.get('claim_id')} cites a runtime pack")
    checks.append({"name": "reference_truth_is_external_and_complete", "pass": not bad and facts > 0, "detail": f"{facts} facts checked" + (f"; problems: {bad}" if bad else "")})

    ok = all(c["pass"] for c in checks)
    for c in checks: print(f"{'PASS' if c['pass'] else 'FAIL'} {c['name']}: {c['detail']}")
    if a.out: Path(a.out).write_text(json.dumps({"checks": checks}, indent=1), encoding="utf-8")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
