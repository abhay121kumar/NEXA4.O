import hashlib,json,subprocess,sys
from pathlib import Path
H=Path(__file__).resolve().parent;R=H.parents[2];F=H/'AUDIT-CONTROLS-FREEZE-v1.2.json';TF=R/'experiments/stage9/recorded-reality-run-2/typed-semantic-v1.0/RUN2-TYPED-SEMANTIC-CONTROLS-FREEZE-v1.0.json'
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest().upper()
def verify_manifest(path):
 j=json.loads(path.read_text());bad=[]
 for x in j['files']:
  p=R/x['path']
  if not p.is_file() or p.stat().st_size!=x['bytes'] or sha(p)!=x['sha256']:bad.append(x['path'])
 return bad
def main():
 bad=verify_manifest(F)+verify_manifest(TF)
 if bad:raise SystemExit('FROZEN_MISMATCH:'+','.join(bad))
 p=subprocess.run([sys.executable,'-B',str(H/'audit_corrected_chain_v12.py')])
 if p.returncode:raise SystemExit('AUDIT_FAIL')
 r=json.loads((H/'AUDIT-RESULT-v1.2.json').read_text())
 if r['status']!='PASS' or r['attacks_detected']!=r['attacks_run'] or r['successful_attacks']:raise SystemExit('AUDIT_RESULT_INVALID')
 print(json.dumps({'status':'PASS','attacks':r['attacks_run'],'detected':r['attacks_detected'],'result_sha256':sha(H/'AUDIT-RESULT-v1.2.json')},indent=2))
if __name__=='__main__':main()
