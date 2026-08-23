from __future__ import annotations

import argparse
import hashlib
import json
import re
import subprocess
import sys
from datetime import datetime
from pathlib import Path


RECIPE={"algorithm":"SHA-256","file_order":"files array order","line_encoding":"UTF-8","line_format":"path + NUL + decimal byte length + NUL + uppercase SHA-256 + LF","aggregate":"SHA-256 of concatenated line bytes"}
def h(path:Path)->str:return hashlib.sha256(path.read_bytes()).hexdigest().upper()
def load(path:Path):return json.loads(path.read_text(encoding="utf-8"))
def run(root:Path,cmd:list[str]):return subprocess.run(cmd,cwd=root,capture_output=True,text=True,encoding="utf-8",errors="replace")


def parsed_test_count(result: subprocess.CompletedProcess[str]) -> int:
 combined = f"{result.stdout}\n{result.stderr}"
 matches = re.findall(r"Ran\s+(\d+)\s+tests?", combined)
 if len(matches) != 1:
  raise RuntimeError("test count was not uniquely machine-observed")
 return int(matches[0])


def main()->int:
 parser=argparse.ArgumentParser(); parser.add_argument("--project-root",type=Path,required=True); parser.add_argument("--output",type=Path,required=True); parser.add_argument("--manifest-output",type=Path,required=True); args=parser.parse_args()
 root=args.project_root.resolve(); out=args.output.resolve(); manifest_out=args.manifest_output.resolve(); out.relative_to(root); manifest_out.relative_to(root); stage=root/"experiments/stage9/recorded-reality"; run5=stage/"run-v0.5"; freeze=stage/"STAGE-9-V0.5-OVERLAY-FREEZE-MANIFEST.json"; receipt=run5/"RUN-START-RECEIPT-v0.5.json"
 f=load(freeze); r=load(receipt)
 if r["freeze_manifest"]["sha256"]!=h(freeze) or datetime.fromisoformat(r["run_started_at_utc"].replace("Z","+00:00"))<=datetime.fromisoformat(f["freeze_created_at_utc"].replace("Z","+00:00")): raise RuntimeError("freeze-before-run failed")
 v4=run(root,[sys.executable,"-B",str(stage/"verify_stage9_result_v04.py"),"--project-root",str(root),"--manifest",str(stage/"run-v0.4/STAGE-9-RUN-MANIFEST-v0.4.json")]); guard=run(root,[sys.executable,"-B",str(stage/"stage9_guardrails_v05.py"),"--project-root",str(root)]); tests=run(root,[sys.executable,"-B",str(stage/"test_stage9_guardrails_v05.py")])
 if v4.returncode or guard.returncode or tests.returncode: raise RuntimeError("v0.5 overlay prerequisite failed")
 v4j=json.loads(v4.stdout); gj=json.loads(guard.stdout); test_count=parsed_test_count(tests)
 state={"schema_version":"stage9-recorded-reality-state-v0.5-overlay","status":"V0.5_OVERLAY_PASS_STAGE9_OPEN_BRIEF_HELD","vision_boundary":"HUMAN -> PURPOSE / INTENT -> NEXA -> REALITY","base_v0.4":{"run_manifest_sha256":h(stage/"run-v0.4/STAGE-9-RUN-MANIFEST-v0.4.json"),"verification":v4j},"v0.5_guardrails":gj,"tests":{"count":test_count,"status":"PASS","count_source":"parsed from unittest output"},"grade_change":"NONE","lane_b_grades":v4j["lane_b_grades_recomputed"],"lane_a_semantic_acceptance":"PENDING_INDEPENDENT_HUMAN_REVIEW","promotion":{"promotion_authorized":False,"approved_stage8_human_purpose_preserved":True,"permitted_gap_when_matching_reality_missing":"GAP_UNDETERMINED(MATCHING_RECORDED_REALITY_FOR_PURPOSE_SUBJECT_MISSING)"},"stage9_closed":False,"stage10_authorized":False,"reproduction_brief_released":False}
 out.parent.mkdir(parents=True,exist_ok=True); out.write_text(json.dumps(state,sort_keys=True,separators=(",",":"))+"\n",encoding="utf-8",newline="\n")
 files=[freeze,receipt,stage/"run-v0.4/STAGE-9-RUN-MANIFEST-v0.4.json",stage/"run-v0.4/RECORDED-REALITY-STATE-v0.4.json",root/"docs/research/purpose-to-reality/STAGE-9-PROMOTION-SCOPE-v0.1.md",stage/"stage9_guardrails_v05.py",out]
 rows=[]
 for p in files:
  data=p.read_bytes(); rows.append({"path":p.relative_to(root).as_posix(),"bytes":len(data),"sha256":hashlib.sha256(data).hexdigest().upper()})
 lines="".join(f"{x['path']}\0{x['bytes']}\0{x['sha256']}\n" for x in rows).encode(); m={"schema_version":"stage9-v0.5-overlay-run-manifest","status":state["status"],"aggregate_recipe":RECIPE,"files":rows,"file_count":len(rows),"total_bytes":sum(x["bytes"] for x in rows),"aggregate_sha256":hashlib.sha256(lines).hexdigest().upper()}; manifest_out.write_text(json.dumps(m,sort_keys=True,separators=(",",":"))+"\n",encoding="utf-8",newline="\n")
 print(json.dumps({"status":state["status"],"v04_verifier":v4j["status"],"guardrails":gj["status"],"tests":test_count,"state_sha256":h(out),"manifest_sha256":h(manifest_out)},sort_keys=True)); return 0


if __name__=="__main__":raise SystemExit(main())
