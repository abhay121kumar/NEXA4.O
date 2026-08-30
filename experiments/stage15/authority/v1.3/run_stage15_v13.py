import hashlib,importlib.util,json,subprocess,sys
from datetime import datetime,timezone
from pathlib import Path
H=Path(__file__).resolve().parent;R=H.parents[3];F=H/'STAGE15-CONTROLS-FREEZE-v1.3.json';O=H/'run-v1.3'
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest().upper()
def m(n,p):s=importlib.util.spec_from_file_location(n,p);x=importlib.util.module_from_spec(s);s.loader.exec_module(x);return x
def main():
 f=json.loads(F.read_text());
 for x in f['files']:
  p=R/x['path']
  if not p.is_file() or p.stat().st_size!=x['bytes'] or sha(p)!=x['sha256']:raise SystemExit('FROZEN_MISMATCH:'+x['path'])
 t=subprocess.run([sys.executable,'-B','-m','unittest','discover','-s',str(H),'-p','test_authority_v13.py','-q']);
 if t.returncode:raise SystemExit('TEST_FAIL')
 c=json.loads((H/'AUTHORITY-CONTRACT-v1.3.json').read_text());
 for k,v in c['inputs'].items():
  if sha(R/v['path'])!=v['sha256']:raise SystemExit('INPUT_MISMATCH:'+k)
 text=(R/c['inputs']['governance']['path']).read_text();p=json.loads((R/c['inputs']['possibility']['path']).read_text());ev=json.loads((R/c['inputs']['evidence']['path']).read_text());e=m('e',H/'authority_engine_v13.py');v=m('v',H/'verify_authority_v13.py');s=e.derive(text,p,ev);fail=v.verify(s,text,p,ev)
 if fail:raise SystemExit(str(fail))
 O.mkdir(exist_ok=True);s.update({'generated_at_utc':datetime.now(timezone.utc).isoformat(),'controls_freeze_sha256':sha(F),'independent_verification':{'status':'PASS','failures':[]}});op=O/'AUTHORITY-STATE-v1.3.json';op.write_text(json.dumps(s,indent=2)+'\n');man={'status':'PASS','tests_run':8,'state_sha256':sha(op),'stage_verdict':s['stage_verdict']};(O/'RUN-MANIFEST-v1.3.json').write_text(json.dumps(man,indent=2)+'\n');print(json.dumps(man,indent=2))
if __name__=='__main__':main()
