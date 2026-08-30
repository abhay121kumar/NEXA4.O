import copy,importlib.util,json,unittest
from pathlib import Path
H=Path(__file__).resolve().parent;R=H.parents[3]
def m(n,p):s=importlib.util.spec_from_file_location(n,p);x=importlib.util.module_from_spec(s);s.loader.exec_module(x);return x
PE=m('pe',R/'experiments/stage11/possibility/v1.3/possibility_engine_v13.py');CE=m('ce',R/'experiments/stage12/constraint/v1.3/constraint_engine_v13.py');KE=m('ke',R/'experiments/stage13/consequence/v1.3/consequence_engine_v13.py');EE=m('ee',R/'experiments/stage14/evidence/v1.3/evidence_engine_v13.py');E=m('e',H/'authority_engine_v13.py');V=m('v',H/'verify_authority_v13.py');G=json.loads((R/'experiments/stage10/gap/v1.1/run-v1.1/GAP-STATE-v1.1.json').read_text());REAL=json.loads((R/'experiments/stage9/recorded-reality-run-2/typed-semantic-v1.0/run-v1.0/RUN2-TYPED-SEMANTIC-RESULT-v1.0.json').read_text());TEXT=(R/'docs/research/purpose-to-reality/SEQUENTIAL-RESEARCH-MAP-v0.1.md').read_text();P=PE.derive(G);C=CE.derive(P,REAL);K=KE.derive(P,C,G);EV=EE.derive(P,C,K,G)
class T(unittest.TestCase):
 def setUp(self):self.s=E.derive(TEXT,P,EV)
 def red(self,fn):x=copy.deepcopy(self.s);fn(x);self.assertTrue(V.verify(x,TEXT,P,EV))
 def test_positive(self):self.assertFalse(V.verify(self.s,TEXT,P,EV))
 def test_identity_permission(self):self.red(lambda x:x['authority_records'].append({'holder_role':'MANUFACTURER','status':'GRANTED'}))
 def test_role(self):self.red(lambda x:x['authority_records'][0].__setitem__('role','BUILD_AUTHORITY'))
 def test_scope(self):self.red(lambda x:x['authority_records'][0].__setitem__('scope',['ALL']))
 def test_time(self):self.red(lambda x:x['authority_records'][0].__setitem__('time_boundary','FOREVER'))
 def test_attribution(self):self.red(lambda x:x['authority_records'][0].__setitem__('holder_role','MANUFACTURER'))
 def test_count(self):self.red(lambda x:x.__setitem__('record_count',999))
 def test_decision(self):self.red(lambda x:x['per_possibility_coverage'][0].__setitem__('decision_state','DECISION_RECORDED'))
if __name__=='__main__':unittest.main()
