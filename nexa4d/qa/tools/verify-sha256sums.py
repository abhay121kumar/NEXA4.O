"""Checks a SHA256SUMS file (as written by PowerShell or by sha256sum: optional BOM, CRLF or LF, '<hash>  <path>' or
'<hash> *<path>') against the files beside it. Prints one line per mismatch and a total; exit 0 when all match.

    python qa/tools/verify-sha256sums.py <folder-with-SHA256SUMS> [...]
"""
import hashlib
import sys
from pathlib import Path


def check(folder: Path) -> tuple[int, int]:
    sums = folder / "SHA256SUMS"
    text = sums.read_bytes().decode("utf-8-sig")
    ok = bad = 0
    for line in text.splitlines():
        line = line.strip()
        if not line:
            continue
        digest, _, name = line.partition(" ")
        name = name.lstrip(" *")
        target = folder / name
        if not target.is_file():
            print(f"MISSING {folder.name}/{name}")
            bad += 1
            continue
        if hashlib.sha256(target.read_bytes()).hexdigest() != digest.lower():
            print(f"CHANGED {folder.name}/{name}")
            bad += 1
        else:
            ok += 1
    print(f"{folder}: {ok} match, {bad} do not")
    return ok, bad


if __name__ == "__main__":
    total_bad = sum(check(Path(a))[1] for a in sys.argv[1:])
    sys.exit(1 if total_bad else 0)
