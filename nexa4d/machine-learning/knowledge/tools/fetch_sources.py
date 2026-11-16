# NEXA knowledge from documents, step 1: fetch the sources the manifest names (owner's instruction of 2026-10-22).
#
# Each document is downloaded with curl (the system certificate store; Python's bundle is stale on this machine) into
# resources/documents/<the source's "folder">/<the source's "file"> (both in the manifest; the file name says what the
# document is, the owner's word of 2026-11-13; the id stays the document's key), which git ignores (owner rules of 2026-11-12
# and 2026-11-13, docs/architecture/RESOURCES-FOLDER-RULES.md: every download goes to its place under resources/, never
# anywhere else). Nothing else is installed or changed. What was fetched is then recorded by the resources tool
# (devops/tools/resources-tool.ps1 register) in resources/sources.json, the one central record (rules 9 and 15): its
# title, publisher, address and fetch time (UTC) come from here, its size and checksum the tool measures itself. The
# list handed to the tool is a made file, so it goes to builds/knowledge/ (rule 3). Until 2026-11-14 this script wrote
# resources/documents/fetched.json instead; document_records.py now reads the same facts from sources.json.
# Usage: python fetch_sources.py [--only id,id]
import argparse
import json
import subprocess
from datetime import datetime, timezone
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
MANIFEST = ROOT / "machine-learning" / "knowledge" / "sources-manifest.json"
RESOURCES = ROOT / "resources"
DOCS = RESOURCES / "documents"
TOOL = ROOT / "devops" / "tools" / "resources-tool.ps1"
ITEMS = ROOT / "builds" / "knowledge" / "fetched-documents-to-record.json"


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--only", default="")
    a = ap.parse_args()
    DOCS.mkdir(parents=True, exist_ok=True)
    manifest = json.loads(MANIFEST.read_text(encoding="utf-8"))
    only = {x.strip() for x in a.only.split(",") if x.strip()}
    items = []
    for s in manifest["sources"]:
        if only and s["id"] not in only:
            continue
        dest = DOCS / s["folder"] / s["file"]   # a source with no "folder" or "file" in the manifest stops the run: nothing is saved blindly
        ext = dest.suffix
        dest.parent.mkdir(parents=True, exist_ok=True)
        r = subprocess.run(["curl", "-s", "-L", "--fail", "--max-time", "300", "-o", str(dest), s["url"]], capture_output=True, text=True)
        if r.returncode != 0 or not dest.exists() or dest.stat().st_size == 0:
            print(f"{s['id']}: NOT fetched (curl exit {r.returncode}) {r.stderr.strip()[:200]}")
            continue
        data = dest.read_bytes()
        kind_ok = data[:5] == b"%PDF-" if ext == ".pdf" else True
        source = {"title": s["title"], "author": s["publisher"], "address": s["url"], "jurisdiction": s.get("jurisdiction"),
                  "obtained": datetime.now(timezone.utc).isoformat(timespec="seconds"),
                  "how": f"fetched by machine-learning/knowledge/tools/fetch_sources.py (manifest id {s['id']})",
                  "looks_like_a_pdf": kind_ok if ext == ".pdf" else None}
        items.append({"file": dest.relative_to(RESOURCES).as_posix(), "source": {k: v for k, v in source.items() if v is not None}})
        print(f"{s['id']}: {len(data):>10} bytes  {'' if kind_ok else 'NOT A PDF'}")
    if not items:
        return
    ITEMS.parent.mkdir(parents=True, exist_ok=True)
    ITEMS.write_text(json.dumps(items, indent=1, ensure_ascii=False), encoding="utf-8")
    r = subprocess.run(["powershell", "-NoProfile", "-File", str(TOOL), "register", "-Items", str(ITEMS)], capture_output=True, text=True)
    print((r.stdout or r.stderr).strip()[-600:])


if __name__ == "__main__":
    main()
