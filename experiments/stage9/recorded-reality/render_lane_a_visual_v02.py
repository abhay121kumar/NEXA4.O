from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path

import pymupdf


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--project-root", type=Path, required=True)
    parser.add_argument("--source", type=Path, required=True)
    parser.add_argument("--output-dir", type=Path, required=True)
    parser.add_argument("--pages", type=int, nargs="+", required=True)
    args = parser.parse_args()
    root = args.project_root.resolve()
    source = args.source.resolve()
    output_dir = args.output_dir.resolve()
    source.relative_to(root)
    output_dir.relative_to(root)
    output_dir.mkdir(parents=True, exist_ok=True)
    results = []
    with pymupdf.open(source) as document:
        for one_based_page in args.pages:
            if one_based_page < 1 or one_based_page > len(document):
                raise ValueError(f"page out of range: {one_based_page}")
            output = output_dir / f"S09-page-{one_based_page:02d}.png"
            document[one_based_page - 1].get_pixmap(matrix=pymupdf.Matrix(2, 2), alpha=False).save(output)
            payload = output.read_bytes()
            results.append({
                "page": one_based_page,
                "path": output.relative_to(root).as_posix(),
                "bytes": len(payload),
                "sha256": hashlib.sha256(payload).hexdigest().upper(),
            })
    print(json.dumps({"status": "RENDERED_FOR_VISUAL_OBSERVATION_ONLY", "files": results}, sort_keys=True))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
