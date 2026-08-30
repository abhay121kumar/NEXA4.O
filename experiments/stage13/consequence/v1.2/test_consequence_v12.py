import copy,importlib.util,json,unittest
from pathlib import Path
H=Path(__file__).resolve().parent;R=H.parents[3]
def m(n,p):s=importlib.util.spec_from_file_location(n,p);x=importlib.util.module_from_spec(s);s.loader.exec_module(x);return x
PE=m('pe',R/'experiments/stage11/possibility/v1.2/possibility_engine_v12.py');CE=m('ce',R/'experiments/stage12/constraint/v1.2/constraint_engine_v12.py');E=m('e',H/'consequence_engine_v12.py');V=m('v',H/'verify_consequence_v12.py');G=json.loads((R/'experiments/stage10/gap/v1.1/run-v1.1/GAP-STATE-v1.1.json').read_text());REAL=json.loads((R/'experiments/stage9/recorded-reality-run-2/typed-semantic-v1.0/run-v1.0/RUN2-TYPED-SEMANTIC-RESULT-v1.0.json').read_text());P=PE.derive(G);C=CE.derive(P,REAL)
class T(unittest.TestCase):
 def setUp(self):self.s=E.derive(P,C,G)
 def red(self,fn):x=copy.deepcopy(self.s);fn(x);self.assertTrue(V.verify(x,P,C,G))
 def test_positive(self):self.assertFalse(V.verify(self.s,P,C,G))
 def test_effect(self):self.red(lambda x:x['consequences'][0].__setitem__('effect','ENGINE_WORKS'))
 def test_relation(self):self.red(lambda x:x['graph']['edges'][0].__setitem__('type','CAUSES'))
 def test_edge(self):self.red(lambda x:x['graph']['edges'].append({'edge_id':'X'}))
 def test_graph_hash(self):self.red(lambda x:x['graph'].__setitem__('graph_sha256','0'*64))
 def test_residual(self):self.red(lambda x:x.__setitem__('residual_codes',['SURPRISE_ESTABLISHED']))
 def test_count(self):self.red(lambda x:x.__setitem__('consequence_count',999))
 def test_surprise(self):self.red(lambda x:x.__setitem__('surprise_count',1))
if __name__=='__main__':unittest.main()
