from __future__ import annotations
import argparse,json,sys
from pathlib import Path
from c9_preflight import PreflightError,validate
def main(argv=None):
    p=argparse.ArgumentParser();p.add_argument("input",type=Path);a=p.parse_args(argv)
    try:r=validate(json.loads(a.input.read_text(encoding="utf-8")))
    except (OSError,json.JSONDecodeError,PreflightError) as e: print(json.dumps({"status":"INVALID_INPUT","error":str(e)},sort_keys=True,separators=(",",":")));return 3
    print(json.dumps(r,sort_keys=True,separators=(",",":")));return 0 if r["ready"] else 2
if __name__=="__main__":sys.exit(main())
