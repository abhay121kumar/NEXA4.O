from __future__ import annotations

import argparse
import csv
import hashlib
import json
from pathlib import Path

from pypdf import PdfReader


ALLOWED_IDS = ("S01", "S02", "S05", "S06", "S07", "S08", "S09", "S10")


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--manifest", type=Path, required=True)
    parser.add_argument("--project-root", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    root = args.project_root.resolve()
    output = args.output.resolve()
    output.relative_to(root)

    with args.manifest.open("r", encoding="utf-8-sig", newline="") as stream:
        rows = {row["source_id"]: row for row in csv.DictReader(stream) if row["source_id"] in ALLOWED_IDS}
    if set(rows) != set(ALLOWED_IDS):
        raise ValueError("manifest does not contain exactly the eight admitted IDs")

    output.parent.mkdir(parents=True, exist_ok=True)
    source_results: list[dict[str, object]] = []
    page_records: list[dict[str, object]] = []
    for source_id in ALLOWED_IDS:
        row = rows[source_id]
        path = (root / row["relative_path"]).resolve()
        path.relative_to(root)
        payload = path.read_bytes()
        observed_hash = hashlib.sha256(payload).hexdigest().upper()
        identity_ok = len(payload) == int(row["bytes"]) and observed_hash == row["sha256"]
        if not identity_ok:
            raise ValueError(f"identity mismatch: {source_id}")
        reader = PdfReader(path)
        for page_number, page in enumerate(reader.pages, start=1):
            text = page.extract_text() or ""
            page_records.append({
                "source_id": source_id,
                "page": page_number,
                "characters": len(text),
                "text": text,
            })
        source_results.append({
            "source_id": source_id,
            "path": row["relative_path"],
            "bytes": len(payload),
            "sha256": observed_hash,
            "pages": len(reader.pages),
            "expected_pages": int(row["pages_or_signature"]),
            "identity_ok": identity_ok,
            "page_count_ok": len(reader.pages) == int(row["pages_or_signature"]),
        })

    with output.open("w", encoding="utf-8", newline="\n") as stream:
        for record in page_records:
            stream.write(json.dumps(record, ensure_ascii=False, sort_keys=True, separators=(",", ":")) + "\n")
    summary = {
        "status": "PASS" if all(row["identity_ok"] and row["page_count_ok"] for row in source_results) else "FAIL",
        "sources": source_results,
        "source_count": len(source_results),
        "page_count": len(page_records),
        "text_index_path": str(output.relative_to(root)).replace("\\", "/"),
        "text_index_bytes": output.stat().st_size,
        "text_index_sha256": hashlib.sha256(output.read_bytes()).hexdigest().upper(),
        "authority_boundary": "Fresh extraction is a navigation aid; original frozen PDFs remain authoritative.",
    }
    print(json.dumps(summary, sort_keys=True))
    return 0 if summary["status"] == "PASS" else 2


if __name__ == "__main__":
    raise SystemExit(main())
