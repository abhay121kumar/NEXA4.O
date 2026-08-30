import hashlib,importlib.util,json,subprocess,sys
from datetime import datetime,timezone
from pathlib import Path
H=Path(__file__).resolve().parent;R=H.parents[3];F=H/'STAGE15-CONTROLS-FREEZE-v1.1.json';O=H/'run-v1.1'
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest().upper()
def m(n,p):s=importlib.util.spec_from_file_location(n,p);x=importlib.util.module_from_spec(s);s.loader.exec_module(x);return x
def main():
 f=json.loads(F.read_text());
 for x in f['files']:
  p=R/x['path'];
  if not p.is_file() or p.stat().st_size!=x['bytes'] or sha(p)!=x['sha256']:raise SystemExit('FROZEN_MISMATCH:'+x['path'])
 t=subprocess.run([sys.executable,'-B','-m','unittest','discover','-s',str(H),'-p','test_authority_v11.py'],capture_output=True,text=True)
 if t.returncode:raise SystemExit('TEST_FAIL\n'+t.stdout+t.stderr)
 c=json.loads((H/'AUTHORITY-CONTRACT-v1.1.json').read_text());paths={k:R/v['path'] for k,v in c['inputs'].items()}
 for k,v in c['inputs'].items():
  if sha(paths[k])!=v['sha256']:raise SystemExit('INPUT_MISMATCH:'+k)
 text=paths['governance'].read_text();p=json.loads(paths['possibility'].read_text());d=json.loads(paths['evidence'].read_text());e=m('a15e_run',H/'authority_engine_v11.py');v=m('a15v_run',H/'verify_authority_v11.py');s=e.derive(text,p,d);fails=v.verify(s,text,p,d)
 if fails:raise SystemExit('VERIFY_FAIL:'+str(fails))
 O.mkdir(parents=True,exist_ok=True);s.update({'generated_at_utc':datetime.now(timezone.utc).isoformat(),'controls_freeze_sha256':sha(F),'independent_verification':{'status':'PASS','failures':[]}});sp=O/'AUTHORITY-STATE-v1.1.json';sp.write_text(json.dumps(s,indent=2)+'\n');man={'status':'PASS','tests_run':8,'state_sha256':sha(sp),'stage_verdict':s['stage_verdict'],'authority_records':s['record_count'],'next_stage_authorized':True};(O/'RUN-MANIFEST-v1.1.json').write_text(json.dumps(man,indent=2)+'\n');print(json.dumps(man,indent=2))
if __name__=='__main__':main()
