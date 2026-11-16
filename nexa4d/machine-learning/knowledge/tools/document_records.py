# NEXA knowledge from documents: which documents were fetched, and each one's file, checksum and fetch time, read from
# the one central record resources/sources.json (written only by devops/tools/resources-tool.ps1; resources rules 9 and
# 15) through the manifest's ids. It replaced resources/documents/fetched.json on 2026-11-14: resources/README.md kept
# that older record only until the resources tool wrote sources.json. Used by extract_text.py and build_pack.py.
import json
from pathlib import Path


def fetched_documents(root):
    """{manifest id: {"file", "sha256", "fetched_utc", "url"}} for every manifest source whose file has a record."""
    root = Path(root)
    manifest = json.loads((root / "machine-learning" / "knowledge" / "sources-manifest.json").read_text(encoding="utf-8"))
    records = {r["file"]: r for r in json.loads((root / "resources" / "sources.json").read_text(encoding="utf-8"))["files"]}
    found = {}
    for source in manifest["sources"]:
        key = f"documents/{source['folder']}/{source['file']}"
        record = records.get(key)
        if record:
            found[source["id"]] = {"file": f"resources/{key}", "sha256": record["sha256"],
                                   "fetched_utc": record["source"]["obtained"], "url": record["source"].get("address", source["url"])}
    return found
