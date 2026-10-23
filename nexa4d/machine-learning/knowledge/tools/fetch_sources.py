# NEXA knowledge from documents, step 1: fetch the sources the manifest names (owner's instruction of 2026-10-22).
#
# Each document is downloaded with curl (the system certificate store; Python's bundle is stale on this machine) into
# builds/knowledge-sources/<id>.<ext>, which git ignores. Nothing else is installed or changed. The run writes
# builds/knowledge-sources/fetched.json: for each source, the file, its size, its sha256 and when it was fetched.
# Usage: python fetch_sources.py [--only id,id]
import argparse
import hashlib
import json
import subprocess
from datetime import datetime, timezone
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
MANIFEST = ROOT / "machine-learning" / "knowledge" / "sources-manifest.json"
OUT = ROOT / "builds" / "knowledge-sources"


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--only", default="")
    a = ap.parse_args()
    OUT.mkdir(parents=True, exist_ok=True)
    manifest = json.loads(MANIFEST.read_text(encoding="utf-8"))
    only = {x.strip() for x in a.only.split(",") if x.strip()}
    record_path = OUT / "fetched.json"
    record = json.loads(record_path.read_text(encoding="utf-8")) if record_path.exists() else {"fetched": {}}
    for s in manifest["sources"]:
        if only and s["id"] not in only:
            continue
        ext = ".pdf" if s["url"].lower().endswith(".pdf") else ".txt"
        dest = OUT / f"{s['id']}{ext}"
        r = subprocess.run(["curl", "-s", "-L", "--fail", "--max-time", "300", "-o", str(dest), s["url"]], capture_output=True, text=True)
        if r.returncode != 0 or not dest.exists() or dest.stat().st_size == 0:
            print(f"{s['id']}: NOT fetched (curl exit {r.returncode}) {r.stderr.strip()[:200]}")
            continue
        data = dest.read_bytes()
        kind_ok = data[:5] == b"%PDF-" if ext == ".pdf" else True
        record["fetched"][s["id"]] = {"file": str(dest.relative_to(ROOT)).replace("\\", "/"), "bytes": len(data), "sha256": hashlib.sha256(data).hexdigest(),
                                      "fetched_utc": datetime.now(timezone.utc).isoformat(timespec="seconds"), "url": s["url"], "looks_like_a_pdf": kind_ok if ext == ".pdf" else None}
        print(f"{s['id']}: {len(data):>10} bytes  sha256 {record['fetched'][s['id']]['sha256'][:16]}  {'' if kind_ok else 'NOT A PDF'}")
    record_path.write_text(json.dumps(record, indent=1), encoding="utf-8")


if __name__ == "__main__":
    main()
