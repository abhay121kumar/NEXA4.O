#!/usr/bin/env python3
"""Compute the canonical SHA-256 custody digest of a directory tree.

The script is read-only: it writes no inventory or other output into the hashed
root. Its only output is one JSON object on stdout.

Canonicalization contract:

* Include every recursively discovered regular file beneath ``root``.
* Reject symbolic links rather than following or silently excluding them.
* Express each path relative to ``root`` with ``/`` separators.
* Sort paths ordinally by their UTF-8 byte sequence.
* Hash each file's bytes with SHA-256 and encode the hex digest uppercase.
* Encode each inventory record as UTF-8 exactly as
  ``path<TAB>bytes<TAB>SHA256<LF>``.
* SHA-256 the concatenation of those encoded records. The empty tree therefore
  hashes the empty byte string.
"""

from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path
from typing import Any


CHUNK_BYTES = 1024 * 1024


def file_sha256(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(CHUNK_BYTES), b""):
            digest.update(chunk)
    return digest.hexdigest().upper()


def canonical_records(root: Path) -> list[tuple[str, int, str]]:
    root = root.resolve(strict=True)
    if not root.is_dir():
        raise ValueError(f"root is not a directory: {root}")

    records: list[tuple[str, int, str]] = []
    for path in root.rglob("*"):
        if path.is_symlink():
            raise ValueError(f"symbolic links are not allowed: {path}")
        if not path.is_file():
            continue
        relative = path.relative_to(root).as_posix()
        records.append((relative, path.stat().st_size, file_sha256(path)))

    records.sort(key=lambda record: record[0].encode("utf-8"))
    return records


def digest_tree(root: Path) -> dict[str, Any]:
    records = canonical_records(root)
    tree_digest = hashlib.sha256()
    total_bytes = 0
    for relative, size, digest in records:
        tree_digest.update(f"{relative}\t{size}\t{digest}\n".encode("utf-8"))
        total_bytes += size
    return {
        "algorithm": "sha256(path<TAB>bytes<TAB>uppercase-file-sha256<LF>)",
        "path_encoding": "UTF-8 root-relative paths with / separators",
        "sort": "ordinal UTF-8 byte order",
        "inclusion": "all recursive regular files; symbolic links rejected",
        "file_count": len(records),
        "total_bytes": total_bytes,
        "sha256": tree_digest.hexdigest().upper(),
    }


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("root", type=Path, help="Directory to hash read-only")
    args = parser.parse_args()
    print(json.dumps(digest_tree(args.root), sort_keys=True))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
