import hashlib,json,subprocess,sys
from datetime import datetime,timezone
from pathlib import Path
H=Path(__file__).resolve().parent;R=H.parents[2];F=H/'IR-CONTROLS-FREEZE-v1.1.json';O=H/'run-v1.1'
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest().upper()
def main():
 f=json.loads(F.read_text())
 for x in f['files']:
  p=R/x['path']
  if not p.is_file() or p.stat().st_size!=x['bytes'] or sha(p)!=x['sha256']:raise SystemExit('FROZEN_MISMATCH:'+x['path'])
 t=subprocess.run([sys.executable,'-B','-m','unittest','discover','-s',str(H),'-p','test_ir_v11.py','-v'],capture_output=True,text=True)
 if t.returncode:raise SystemExit('TEST_FAIL\n'+t.stdout+t.stderr)
 import verify_ir_v11 as v
 checks=v.evaluate(R);fails=[x for x in checks if x['result']!='PASS']
 if fails:raise SystemExit('VERIFY_FAIL:'+str(fails))
 result={'schema_version':'ir-result-v1.1','completed_utc':datetime.now(timezone.utc).isoformat(),'status':'PASS','saved_chain_checks':len(checks),'adversarial_and_cross_stage_tests':12,'failures':[],'terminal_state':{'result':'HOLD','residual':'NO_EVIDENCE_DERIVED_SOLUTION_METHOD'},'honesty_boundary':'PASS proves replay, derivation consistency and tested rejection power; it does not prove a solution exists or that underdetermined claims are true.'}
 O.mkdir(parents=True,exist_ok=True);p=O/'IR-RESULT-v1.1.json';p.write_text(json.dumps(result,indent=2)+'\n');m={'status':'PASS','result_sha256':sha(p),'tests_run':12,'saved_chain_checks':len(checks),'final_gate_reached':True};(O/'RUN-MANIFEST-v1.1.json').write_text(json.dumps(m,indent=2)+'\n');print(json.dumps(m,indent=2))
if __name__=='__main__':main()
