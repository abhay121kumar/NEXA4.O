import hashlib,json,subprocess,sys
from datetime import datetime,timezone
from pathlib import Path
H=Path(__file__).resolve().parent;R=H.parents[2];F=H/'IR-CONTROLS-FREEZE-v1.2.json';O=H/'run-v1.2'
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest().upper()
def main():
 f=json.loads(F.read_text());
 for x in f['files']:
  p=R/x['path']
  if not p.is_file() or p.stat().st_size!=x['bytes'] or sha(p)!=x['sha256']:raise SystemExit('FROZEN_MISMATCH:'+x['path'])
 t=subprocess.run([sys.executable,'-B','-m','unittest','discover','-s',str(H),'-p','test_ir_v12.py','-q']);
 if t.returncode:raise SystemExit('TEST_FAIL')
 import verify_ir_v12 as v;c=json.loads((H/'IR-CONTRACT-v1.2.json').read_text())
 for k,x in c['inputs'].items():
  if sha(R/x['path'])!=x['sha256']:raise SystemExit('INPUT_MISMATCH:'+k)
 checks=v.verify(R,c);fail=[x for x in checks if x['result']!='PASS']
 if fail:raise SystemExit(str(fail))
 result={'schema_version':'ir-result-v1.2','completed_utc':datetime.now(timezone.utc).isoformat(),'status':'PASS','independent_checks':checks,'cross_stage_tests':8,'terminal_state':{'result':'HOLD','residual':'NO_EVIDENCE_DERIVED_SOLUTION_METHOD'},'non_claim':'INTEGRATION_PASS_DOES_NOT_PROVE_A_SOLUTION_EXISTS'};O.mkdir(exist_ok=True);p=O/'IR-RESULT-v1.2.json';p.write_text(json.dumps(result,indent=2)+'\n');man={'status':'PASS','result_sha256':sha(p),'tests_run':8,'independent_checks':len(checks),'final_gate_reached':True};(O/'RUN-MANIFEST-v1.2.json').write_text(json.dumps(man,indent=2)+'\n');print(json.dumps(man,indent=2))
if __name__=='__main__':main()
