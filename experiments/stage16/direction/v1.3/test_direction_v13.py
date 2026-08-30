import copy,importlib.util,json,unittest
from pathlib import Path
H=Path(__file__).resolve().parent;R=H.parents[3]
def m(n,p):s=importlib.util.spec_from_file_location(n,p);x=importlib.util.module_from_spec(s);s.loader.exec_module(x);return x
PE=m('pe',R/'experiments/stage11/possibility/v1.3/possibility_engine_v13.py');CE=m('ce',R/'experiments/stage12/constraint/v1.3/constraint_engine_v13.py');KE=m('ke',R/'experiments/stage13/consequence/v1.3/consequence_engine_v13.py');EE=m('ee',R/'experiments/stage14/evidence/v1.3/evidence_engine_v13.py');AE=m('ae',R/'experiments/stage15/authority/v1.3/authority_engine_v13.py');E=m('e',H/'direction_engine_v13.py');V=m('v',H/'verify_direction_v13.py');G=json.loads((R/'experiments/stage10/gap/v1.1/run-v1.1/GAP-STATE-v1.1.json').read_text());REAL=json.loads((R/'experiments/stage9/recorded-reality-run-2/typed-semantic-v1.0/run-v1.0/RUN2-TYPED-SEMANTIC-RESULT-v1.0.json').read_text());TEXT=(R/'docs/research/purpose-to-reality/SEQUENTIAL-RESEARCH-MAP-v0.1.md').read_text();P=PE.derive(G);C=CE.derive(P,REAL);K=KE.derive(P,C,G);EV=EE.derive(P,C,K,G);A=AE.derive(TEXT,P,EV)
class T(unittest.TestCase):
 def setUp(self):self.s=E.derive(P,EV,A,K)
 def red(self,fn):x=copy.deepcopy(self.s);fn(x);self.assertTrue(V.verify(x,P,EV,A,K))
 def test_positive(self):self.assertFalse(V.verify(self.s,P,EV,A,K))
 def test_route(self):self.red(lambda x:x['routes'].append({'state':'ACCOUNTABLE_DIRECTION'}))
 def test_residual(self):self.red(lambda x:x.__setitem__('terminal_residual_code','SOLUTION_ESTABLISHED'))
 def test_advice(self):self.red(lambda x:x.__setitem__('advice','BUILD NOW'))
 def test_request(self):self.red(lambda x:x['information_requests'][0].__setitem__('type','SOLUTION_APPROVED'))
 def test_gate(self):self.red(lambda x:x['routes'][0].__setitem__('gates',[]))
 def test_modality(self):self.red(lambda x:x.__setitem__('overall_result','ACCOUNTABLE_DIRECTION'))
 def test_nonclaim(self):self.red(lambda x:x['non_claims'].__setitem__(0,'RECOMMENDED'))
if __name__=='__main__':unittest.main()
