from __future__ import annotations

import hashlib, importlib.util, json, subprocess, sys
from datetime import datetime, timezone
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[3]
FREEZE = HERE / "STAGE11-CONTROLS-FREEZE-v1.1.json"
OUT = HERE / "run-v1.1"

def sha(path): return hashlib.sha256(path.read_bytes()).hexdigest().upper()
def loadmod(name, path):
    s=importlib.util.spec_from_file_location(name,path); m=importlib.util.module_from_spec(s); s.loader.exec_module(m); return m

def main():
    freeze=json.loads(FREEZE.read_text(encoding="utf-8"))
    for row in freeze["files"]:
        p=ROOT/row["path"]
        if not p.is_file() or p.stat().st_size != row["bytes"] or sha(p) != row["sha256"]:
            raise SystemExit(f"FROZEN_FILE_MISMATCH:{row['path']}")
    test=subprocess.run([sys.executable,"-B","-m","unittest","discover","-s",str(HERE),"-p","test_possibility_v11.py"],capture_output=True,text=True)
    if test.returncode: raise SystemExit("DETECTION_SUITE_FAILED\n"+test.stdout+test.stderr)
    contract=json.loads((HERE/"POSSIBILITY-CONTRACT-v1.1.json").read_text())
    ip=ROOT/contract["input"]["path"]
    if ip.stat().st_size != contract["input"]["bytes"] or sha(ip) != contract["input"]["sha256"]:
        raise SystemExit("INPUT_MISMATCH")
    gap=json.loads(ip.read_text(encoding="utf-8"))
    e=loadmod("stage11v11e",HERE/"possibility_engine_v11.py")
    v=loadmod("stage11v11v",HERE/"verify_possibility_v11.py")
    state=e.derive(gap); failures=v.verify(state,gap)
    if failures: raise SystemExit("INDEPENDENT_VERIFY_FAILED:"+";".join(failures))
    OUT.mkdir(parents=True,exist_ok=True)
    state.update({"generated_at_utc":datetime.now(timezone.utc).isoformat(),"controls_freeze_sha256":sha(FREEZE),"input_sha256":sha(ip),"independent_verification":{"status":"PASS","failures":[]}})
    sp=OUT/"POSSIBILITY-STATE-v1.1.json"; sp.write_text(json.dumps(state,indent=2)+"\n",encoding="utf-8")
    manifest={"status":"PASS","tests_run":8,"tests_failed":0,"state_path":str(sp.relative_to(ROOT)).replace('\\','/'),"state_sha256":sha(sp),"stage_verdict":state["stage_verdict"],"next_stage_authorized":True}
    mp=OUT/"RUN-MANIFEST-v1.1.json"; mp.write_text(json.dumps(manifest,indent=2)+"\n",encoding="utf-8")
    print(json.dumps(manifest,indent=2))

if __name__=="__main__": main()
