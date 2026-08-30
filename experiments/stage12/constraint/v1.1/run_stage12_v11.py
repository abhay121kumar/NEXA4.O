import hashlib,importlib.util,json,subprocess,sys
from datetime import datetime,timezone
from pathlib import Path
H=Path(__file__).resolve().parent;R=H.parents[3];F=H/'STAGE12-CONTROLS-FREEZE-v1.1.json';O=H/'run-v1.1'
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest().upper()
def mod(n,p):s=importlib.util.spec_from_file_location(n,p);m=importlib.util.module_from_spec(s);s.loader.exec_module(m);return m
def main():
 f=json.loads(F.read_text());
 for x in f['files']:
  p=R/x['path'];
  if not p.is_file() or p.stat().st_size!=x['bytes'] or sha(p)!=x['sha256']:raise SystemExit('FROZEN_MISMATCH:'+x['path'])
 t=subprocess.run([sys.executable,'-B','-m','unittest','discover','-s',str(H),'-p','test_constraint_v11.py'],capture_output=True,text=True)
 if t.returncode:raise SystemExit('TEST_FAIL\n'+t.stdout+t.stderr)
 c=json.loads((H/'CONSTRAINT-CONTRACT-v1.1.json').read_text());p_path=R/c['inputs']['possibility']['path'];r_path=R/c['inputs']['reality']['path']
 for key,path in [('possibility',p_path),('reality',r_path)]:
  if sha(path)!=c['inputs'][key]['sha256']:raise SystemExit('INPUT_MISMATCH:'+key)
 p=json.loads(p_path.read_text());r=json.loads(r_path.read_text());e=mod('c12e_run',H/'constraint_engine_v11.py');v=mod('c12v_run',H/'verify_constraint_v11.py');s=e.derive(p,r);fails=v.verify(s,p,r)
 if fails:raise SystemExit('VERIFY_FAIL:'+str(fails))
 O.mkdir(parents=True,exist_ok=True);s.update({'generated_at_utc':datetime.now(timezone.utc).isoformat(),'controls_freeze_sha256':sha(F),'independent_verification':{'status':'PASS','failures':[]}});sp=O/'CONSTRAINT-STATE-v1.1.json';sp.write_text(json.dumps(s,indent=2)+'\n')
 man={'status':'PASS','tests_run':8,'state_sha256':sha(sp),'stage_verdict':s['stage_verdict'],'next_stage_authorized':True};(O/'RUN-MANIFEST-v1.1.json').write_text(json.dumps(man,indent=2)+'\n');print(json.dumps(man,indent=2))
if __name__=='__main__':main()
