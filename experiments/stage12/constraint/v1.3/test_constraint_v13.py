import copy,importlib.util,json,unittest
from pathlib import Path
H=Path(__file__).resolve().parent;R=H.parents[3]
def m(n,p):s=importlib.util.spec_from_file_location(n,p);x=importlib.util.module_from_spec(s);s.loader.exec_module(x);return x
E=m('e',H/'constraint_engine_v13.py');V=m('v',H/'verify_constraint_v13.py');P=json.loads((R/'experiments/stage11/possibility/v1.3/fixture-placeholder.json').read_text()) if False else None;REAL=json.loads((R/'experiments/stage9/recorded-reality-run-2/typed-semantic-v1.0/run-v1.0/RUN2-TYPED-SEMANTIC-RESULT-v1.0.json').read_text());G=json.loads((R/'experiments/stage10/gap/v1.1/run-v1.1/GAP-STATE-v1.1.json').read_text());PE=m('pe',R/'experiments/stage11/possibility/v1.3/possibility_engine_v13.py');P=PE.derive(G)
class T(unittest.TestCase):
 def setUp(self):self.s=E.derive(P,REAL)
 def red(self,fn):x=copy.deepcopy(self.s);fn(x);self.assertTrue(V.verify(x,P,REAL))
 def test_positive(self):self.assertFalse(V.verify(self.s,P,REAL))
 def test_injection(self):self.red(lambda x:x['constraints'].append({'constraint_id':'X'}))
 def test_provenance(self):self.red(lambda x:x['source_state_hashes'].__setitem__('reality','0'*64))
 def test_residual(self):self.red(lambda x:x.__setitem__('residual_codes',['PHYSICS_VERIFIED']))
 def test_count(self):self.red(lambda x:x.__setitem__('constraint_count',999))
 def test_quantity(self):self.red(lambda x:x.__setitem__('quantitative_relations',[{'value':999}]))
 def test_negation(self):self.red(lambda x:x['constraints'][0].__setitem__('type','METHOD_IDENTIFIED'))
 def test_nonclaim(self):self.red(lambda x:x['non_claims'].__setitem__(0,'PHYSICS_PROVEN'))
if __name__=='__main__':unittest.main()
