from __future__ import annotations
import importlib.util,json
from pathlib import Path

STATE_PATHS={
 'gap':'experiments/stage10/gap/v1.1/run-v1.1/GAP-STATE-v1.1.json',
 'reality':'experiments/stage9/recorded-reality-run-2/typed-semantic-v1.0/run-v1.0/RUN2-TYPED-SEMANTIC-RESULT-v1.0.json',
 'possibility':'experiments/stage11/possibility/v1.1/run-v1.1/POSSIBILITY-STATE-v1.1.json',
 'constraint':'experiments/stage12/constraint/v1.1/run-v1.1/CONSTRAINT-STATE-v1.1.json',
 'consequence':'experiments/stage13/consequence/v1.1/run-v1.1/CONSEQUENCE-STATE-v1.1.json',
 'evidence':'experiments/stage14/evidence/v1.1/run-v1.1/EVIDENCE-STATE-v1.1.json',
 'authority':'experiments/stage15/authority/v1.1/run-v1.1/AUTHORITY-STATE-v1.1.json',
 'direction':'experiments/stage16/direction/v1.1/run-v1.1/DIRECTION-STATE-v1.1.json'}
VERIFIERS={
 'possibility':'experiments/stage11/possibility/v1.1/verify_possibility_v11.py',
 'constraint':'experiments/stage12/constraint/v1.1/verify_constraint_v11.py',
 'consequence':'experiments/stage13/consequence/v1.1/verify_consequence_v11.py',
 'evidence':'experiments/stage14/evidence/v1.1/verify_evidence_v11.py',
 'authority':'experiments/stage15/authority/v1.1/verify_authority_v11.py',
 'direction':'experiments/stage16/direction/v1.1/verify_direction_v11.py'}
GOVERNANCE='docs/research/purpose-to-reality/OWNER-DIRECTION-MACHINE-STAGE-EXECUTION-v2-2026-08-29.md'
def load_module(root,name):
 p=root/VERIFIERS[name];s=importlib.util.spec_from_file_location('irv_'+name,p);m=importlib.util.module_from_spec(s);s.loader.exec_module(m);return m
def load_states(root):return {k:json.loads((root/p).read_text(encoding='utf-8')) for k,p in STATE_PATHS.items()}
def evaluate(root:Path,states=None):
 s=states or load_states(root);v={k:load_module(root,k) for k in VERIFIERS};gov=(root/GOVERNANCE).read_text(encoding='utf-8'); checks=[]
 def add(name,fail):checks.append({'name':name,'result':'PASS' if not fail else 'FAIL','failures':fail})
 add('IR-A Stage11 independent recomputation',v['possibility'].verify(s['possibility'],s['gap']))
 add('IR-A Stage12 independent recomputation',v['constraint'].verify(s['constraint'],s['possibility'],s['reality']))
 add('IR-B Stage13 independent recomputation',v['consequence'].verify(s['consequence'],s['possibility'],s['constraint'],s['gap']))
 add('IR-B Stage14 independent recomputation',v['evidence'].verify(s['evidence'],s['possibility'],s['constraint'],s['consequence'],s['gap']))
 add('IR-C Stage15 independent recomputation',v['authority'].verify(s['authority'],gov,s['possibility'],s['evidence']))
 add('IR-C Stage16 independent recomputation',v['direction'].verify(s['direction'],s['possibility'],s['evidence'],s['authority'],s['consequence']))
 expected={'possibility':'UNDERDETERMINED','constraint':'UNDERDETERMINED','consequence':'UNDERDETERMINED'}
 for k,val in expected.items():add('terminal '+k,[] if s[k].get('stage_verdict')==val else ['wrong verdict'])
 add('terminal direction HOLD',[] if s['direction'].get('overall_result')=='HOLD' else ['not HOLD'])
 add('terminal residual exact',[] if s['direction'].get('terminal_residual')=='NO_EVIDENCE_DERIVED_SOLUTION_METHOD' else ['wrong residual'])
 return checks
