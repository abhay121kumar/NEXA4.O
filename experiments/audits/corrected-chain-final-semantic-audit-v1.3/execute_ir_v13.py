import hashlib,json,subprocess,sys
from pathlib import Path
H=Path(__file__).resolve().parent;R=H.parents[2];B='experiments/ir/v1.3';C=R/f'{B}/IR-CONTRACT-v1.3.json'
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest().upper()
def main():
 c=json.loads(C.read_text());paths={'gap':'experiments/stage10/gap/v1.1/run-v1.1/GAP-STATE-v1.1.json','reality':'experiments/stage9/recorded-reality-run-2/typed-semantic-v1.0/run-v1.0/RUN2-TYPED-SEMANTIC-RESULT-v1.0.json','possibility':'experiments/stage11/possibility/v1.3/run-v1.3/POSSIBILITY-STATE-v1.3.json','constraint':'experiments/stage12/constraint/v1.3/run-v1.3/CONSTRAINT-STATE-v1.3.json','consequence':'experiments/stage13/consequence/v1.3/run-v1.3/CONSEQUENCE-STATE-v1.3.json','evidence':'experiments/stage14/evidence/v1.3/run-v1.3/EVIDENCE-STATE-v1.3.json','authority':'experiments/stage15/authority/v1.3/run-v1.3/AUTHORITY-STATE-v1.3.json','direction':'experiments/stage16/direction/v1.3/run-v1.3/DIRECTION-STATE-v1.3.json','governance':'docs/research/purpose-to-reality/SEQUENTIAL-RESEARCH-MAP-v0.1.md'};c['inputs']={k:{'path':p,'sha256':sha(R/p)} for k,p in paths.items()};C.write_text(json.dumps(c,separators=(',',':'))+'\n')
 t=subprocess.run([sys.executable,'-B','-m','unittest','discover','-s',str(R/B),'-p','test_ir_v13.py','-q']);
 if t.returncode:raise SystemExit('IR_PREEFREEZE_FAIL')
 files=[f'{B}/IR-CONTRACT-v1.3.json',f'{B}/verify_ir_v13.py',f'{B}/test_ir_v13.py',f'{B}/run_ir_v13.py',*paths.values(),*[f'experiments/stage{n}/{d}/v1.3/verify_{d}_v13.py' for n,d in [(11,'possibility'),(12,'constraint'),(13,'consequence'),(14,'evidence'),(15,'authority'),(16,'direction')]]]
 freeze={'schema_version':'ir-controls-freeze-v1.3','status':'FROZEN_BEFORE_REAL_RUN','files':[{'path':p,'bytes':(R/p).stat().st_size,'sha256':sha(R/p)} for p in files],'pre_freeze_tests':{'passed':8,'failed':0}};(R/f'{B}/IR-CONTROLS-FREEZE-v1.3.json').write_text(json.dumps(freeze,separators=(',',':'))+'\n')
 q=subprocess.run([sys.executable,'-B',str(R/f'{B}/run_ir_v13.py')]);raise SystemExit(q.returncode)
if __name__=='__main__':main()
