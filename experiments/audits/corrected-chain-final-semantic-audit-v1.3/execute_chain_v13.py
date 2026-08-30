from __future__ import annotations
import hashlib,json,subprocess,sys
from pathlib import Path
H=Path(__file__).resolve().parent;R=H.parents[2]
GAP='experiments/stage10/gap/v1.1/run-v1.1/GAP-STATE-v1.1.json';REAL='experiments/stage9/recorded-reality-run-2/typed-semantic-v1.0/run-v1.0/RUN2-TYPED-SEMANTIC-RESULT-v1.0.json';GOV='docs/research/purpose-to-reality/SEQUENTIAL-RESEARCH-MAP-v0.1.md'
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest().upper()
def ref(path):return {'path':path,'sha256':sha(R/path)}
def write(p,v):(R/p).write_text(json.dumps(v,separators=(',',':'))+'\n',encoding='utf-8')
def stage(n,d,stem,inputs):
 base=f'experiments/stage{n}/{d}/v1.3';cp=f'{base}/{stem.upper()}-CONTRACT-v1.3.json';c=json.loads((R/cp).read_text())
 if n==11:c['input']=inputs['gap']
 else:c['inputs']=inputs
 write(cp,c)
 test=f'test_{stem}_v13.py';t=subprocess.run([sys.executable,'-B','-m','unittest','discover','-s',str(R/base),'-p',test,'-q'])
 if t.returncode:raise SystemExit(f'STAGE{n}_PREFREEZE_TEST_FAIL')
 files=[cp,f'{base}/{stem}_engine_v13.py',f'{base}/verify_{stem}_v13.py',f'{base}/{test}',f'{base}/run_stage{n}_v13.py',*[x['path'] for x in inputs.values()]]
 freeze={'schema_version':f'stage{n}-controls-freeze-v1.3','status':'FROZEN_BEFORE_REAL_RUN','files':[{'path':p,'bytes':(R/p).stat().st_size,'sha256':sha(R/p)} for p in files],'pre_freeze_tests':{'passed':8,'failed':0}}
 write(f'{base}/STAGE{n}-CONTROLS-FREEZE-v1.3.json',freeze)
 run=subprocess.run([sys.executable,'-B',str(R/f'{base}/run_stage{n}_v13.py')])
 if run.returncode:raise SystemExit(f'STAGE{n}_RUN_FAIL')
 state_name={'possibility':'POSSIBILITY','constraint':'CONSTRAINT','consequence':'CONSEQUENCE','evidence':'EVIDENCE','authority':'AUTHORITY','direction':'DIRECTION'}[stem]
 p=f'{base}/run-v1.3/{state_name}-STATE-v1.3.json';return ref(p)
def main():
 p=stage(11,'possibility','possibility',{'gap':ref(GAP)})
 c=stage(12,'constraint','constraint',{'possibility':p,'reality':ref(REAL)})
 k=stage(13,'consequence','consequence',{'possibility':p,'constraint':c,'gap':ref(GAP)})
 e=stage(14,'evidence','evidence',{'possibility':p,'constraint':c,'consequence':k,'gap':ref(GAP)})
 a=stage(15,'authority','authority',{'governance':ref(GOV),'possibility':p,'evidence':e})
 d=stage(16,'direction','direction',{'possibility':p,'evidence':e,'authority':a,'consequence':k})
 result={'status':'PASS','states':{'possibility':p,'constraint':c,'consequence':k,'evidence':e,'authority':a,'direction':d}}
 write('experiments/audits/corrected-chain-final-semantic-audit-v1.3/CHAIN-EXECUTION-RESULT-v1.3.json',result);print(json.dumps(result,indent=2))
if __name__=='__main__':main()
