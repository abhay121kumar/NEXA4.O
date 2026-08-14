from __future__ import annotations

import argparse
import json
from pathlib import Path
import sys

from c6_preflight import PreflightError, evaluate_document


def main(argv=None):
    parser = argparse.ArgumentParser(description="Stage 7 C6 synthetic public preflight")
    parser.add_argument("input", type=Path)
    args = parser.parse_args(argv)
    try:
        payload = json.loads(args.input.read_text(encoding="utf-8"))
        result = evaluate_document(payload)
    except (OSError, json.JSONDecodeError, PreflightError) as exc:
        print(json.dumps({"status":"INVALID_INPUT","error":str(exc)}, sort_keys=True, separators=(",", ":")))
        return 3
    print(json.dumps(result, sort_keys=True, separators=(",", ":")))
    return 0 if result.get("pass") or result.get("valid") else 2


if __name__ == "__main__":
    sys.exit(main())
