"""Build the frozen-input Run-2 v1.1 semantic-review candidate package."""

from __future__ import annotations

import argparse
import json
from pathlib import Path

from run2_candidate_v11 import write_candidate


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--project-root", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    root = args.project_root.resolve()
    output = args.output.resolve()
    output.relative_to(root)
    output.parent.mkdir(parents=True, exist_ok=True)
    print(json.dumps(write_candidate(root, output), indent=2, sort_keys=True))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

