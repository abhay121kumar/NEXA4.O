from __future__ import annotations

import argparse
import json
from pathlib import Path
import sys

from semantic_scorer import InputError, score


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="Score generic Stage 7 semantic JSON")
    parser.add_argument("input", type=Path)
    args = parser.parse_args(argv)
    try:
        payload = json.loads(args.input.read_text(encoding="utf-8"))
        report = score(payload)
    except (OSError, json.JSONDecodeError, InputError) as exc:
        print(json.dumps({"error": str(exc), "score_status": "INVALID_INPUT"}, sort_keys=True, separators=(",", ":")))
        return 3
    print(json.dumps(report, sort_keys=True, separators=(",", ":")))
    return 0 if report["pass"] else 2


if __name__ == "__main__":
    sys.exit(main())
