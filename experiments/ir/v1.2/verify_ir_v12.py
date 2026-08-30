from __future__ import annotations
import importlib.util,json
from pathlib import Path
VP={'possibility':'experiments/stage11/possibility/v1.2/verify_possibility_v12.py','constraint':'experiments/stage12/constraint/v1.2/verify_constraint_v12.py','consequence':'experiments/stage13/consequence/v1.2/verify_consequence_v12.py','evidence':'experiments/stage14/evidence/v1.2/verify_evidence_v12.py','authority':'experiments/stage15/authority/v1.2/verify_authority_v12.py','direction':'experiments/stage16/direction/v1.2/verify_direction_v12.py'}
def m(root,n):s=importlib.util.spec_from_file_location('ir12_'+n,root/VP[n]);x=importlib.util.module_from_spec(s);s.loader.exec_module(x);return x
def load(root,contract):return {k:(root/v['path']).read_text() if k=='governance' else json.loads((root/v['path']).read_text()) for k,v in contract['inputs'].items()}
def verify(root:Path,contract,states=None):
 s=states or load(root,contract);v={k:m(root,k) for k in VP};checks=[]
 def add(name,f):checks.append({'name':name,'result':'PASS' if not f else 'FAIL','failures':f})
 add('Stage11 complete semantic recomputation',v['possibility'].verify(s['possibility'],s['gap']));add('Stage12 complete semantic recomputation',v['constraint'].verify(s['constraint'],s['possibility'],s['reality']));add('Stage13 complete semantic recomputation',v['consequence'].verify(s['consequence'],s['possibility'],s['constraint'],s['gap']));add('Stage14 complete semantic recomputation',v['evidence'].verify(s['evidence'],s['possibility'],s['constraint'],s['consequence'],s['gap']));add('Stage15 exact authority recomputation',v['authority'].verify(s['authority'],s['governance'],s['possibility'],s['evidence']));add('Stage16 complete semantic recomputation',v['direction'].verify(s['direction'],s['possibility'],s['evidence'],s['authority'],s['consequence']))
 add('terminal HOLD',[] if s['direction']['overall_result']=='HOLD' else ['not HOLD']);add('terminal residual exact',[] if s['direction']['terminal_residual_code']=='NO_EVIDENCE_DERIVED_SOLUTION_METHOD' else ['wrong residual'])
 return checks
