from __future__ import annotations
import argparse, json, sys
from pathlib import Path
from human_study import ProtocolError, generate_schedule, score_timings, validate_facilitator_events, validate_gates, validate_roster

def main(argv=None):
    parser=argparse.ArgumentParser(description="Synthetic C8 public preflight")
    parser.add_argument("kind",choices=("roster","schedule","timing","facilitator","gates")); parser.add_argument("input",type=Path); parser.add_argument("--seed")
    args=parser.parse_args(argv)
    try:
        payload=json.loads(args.input.read_text(encoding="utf-8"))
        result={"roster":lambda:validate_roster(payload),"schedule":lambda:generate_schedule(args.seed,payload),"timing":lambda:score_timings(payload),"facilitator":lambda:validate_facilitator_events(payload),"gates":lambda:validate_gates(payload)}[args.kind]()
    except (OSError,json.JSONDecodeError,ProtocolError) as exc:
        print(json.dumps({"status":"INVALID_INPUT","error":str(exc)},sort_keys=True,separators=(",",":"))); return 3
    print(json.dumps(result,sort_keys=True,separators=(",",":")))
    if args.kind == "timing":
        return 0 if result["pass"] else 2
    return 0
if __name__=="__main__": sys.exit(main())
