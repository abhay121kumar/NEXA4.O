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
def h(data:bytes)->str:return hashlib.sha256(data).hexdigest().upper()
def load(path:Path):return json.loads(path.read_text(encoding="utf-8"))


def parsed_test_count(result: subprocess.CompletedProcess[str]) -> int | None:
 combined=f"{result.stdout}\n{result.stderr}"
 matches=re.findall(r"Ran\s+(\d+)\s+tests?",combined)
 return int(matches[0]) if len(matches)==1 else None


def main()->int:
 p=argparse.ArgumentParser(); p.add_argument("--project-root",type=Path,required=True); p.add_argument("--manifest",type=Path,required=True); a=p.parse_args(); root=a.project_root.resolve(); mp=a.manifest.resolve(); mp.relative_to(root); m=load(mp); failures=[]; lines=[]
 if m.get("aggregate_recipe")!=RECIPE: failures.append({"reason":"AGGREGATE_RECIPE_MISMATCH"})
 for row in m.get("files",[]):
  path=root/row["path"]
  if not path.is_file():failures.append({"path":row["path"],"reason":"UNAVAILABLE"});continue
  data=path.read_bytes(); observed=h(data); lines.append(f"{row['path']}\0{len(data)}\0{observed}\n")
  if len(data)!=row["bytes"] or observed!=row["sha256"]:failures.append({"path":row["path"],"reason":"IDENTITY_MISMATCH"})
 if h("".join(lines).encode())!=m.get("aggregate_sha256"):failures.append({"reason":"AGGREGATE_MISMATCH"})
 stage=root/"experiments/stage9/recorded-reality"; freeze=stage/"STAGE-9-V0.5-OVERLAY-FREEZE-MANIFEST.json"; receipt=load(stage/"run-v0.5/RUN-START-RECEIPT-v0.5.json"); f=load(freeze)
 if receipt["freeze_manifest"]["sha256"]!=h(freeze.read_bytes()) or datetime.fromisoformat(receipt["run_started_at_utc"].replace("Z","+00:00"))<=datetime.fromisoformat(f["freeze_created_at_utc"].replace("Z","+00:00")):failures.append({"reason":"FREEZE_BEFORE_RUN_FAILED"})
 v4=subprocess.run([sys.executable,"-B",str(stage/"verify_stage9_result_v04.py"),"--project-root",str(root),"--manifest",str(stage/"run-v0.4/STAGE-9-RUN-MANIFEST-v0.4.json")],cwd=root,capture_output=True,text=True); guard=subprocess.run([sys.executable,"-B",str(stage/"stage9_guardrails_v05.py"),"--project-root",str(root)],cwd=root,capture_output=True,text=True); tests=subprocess.run([sys.executable,"-B",str(stage/"test_stage9_guardrails_v05.py")],cwd=root,capture_output=True,text=True)
 if v4.returncode:failures.append({"reason":"V0.4_BASE_VERIFICATION_FAILED"})
 if guard.returncode:failures.append({"reason":"V0.5_GUARDRAILS_FAILED"})
 test_count=parsed_test_count(tests)
 if tests.returncode or test_count is None:failures.append({"reason":"V0.5_GUARDRAIL_TESTS_FAILED_OR_UNMEASURED"})
 state=load(stage/"run-v0.5/RECORDED-REALITY-STATE-v0.5.json")
 if state.get("status")!="V0.5_OVERLAY_PASS_STAGE9_OPEN_BRIEF_HELD" or state.get("stage9_closed") is not False or state.get("stage10_authorized") is not False or state.get("reproduction_brief_released") is not False:failures.append({"reason":"FAIL_CLOSED_STATE_MISMATCH"})
 if state.get("tests",{}).get("count")!=test_count:failures.append({"reason":"TEST_COUNT_STATE_MISMATCH"})
 result={"status":"PASS" if not failures else "FAIL","files_checked":len(lines),"exact_recipe":"PASS" if m.get("aggregate_recipe")==RECIPE else "FAIL","freeze_before_run":"PASS" if not any(x["reason"]=="FREEZE_BEFORE_RUN_FAILED" for x in failures) else "FAIL","v0.4_base":"PASS" if not v4.returncode else "FAIL","v0.5_guardrails":"PASS" if not guard.returncode else "FAIL","v0.5_guardrail_tests":{"status":"PASS" if not tests.returncode and test_count is not None else "FAIL","count":test_count},"grade_change":"NONE","stage9_closed":False,"stage10_authorized":False,"failures":failures}; print(json.dumps(result,sort_keys=True));return 0 if not failures else 2


if __name__=="__main__":raise SystemExit(main())
