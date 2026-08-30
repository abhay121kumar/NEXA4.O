import copy,importlib.util,json,unittest
from pathlib import Path
H=Path(__file__).resolve().parent;R=H.parents[3]
def m(n,p):s=importlib.util.spec_from_file_location(n,p);x=importlib.util.module_from_spec(s);s.loader.exec_module(x);return x
PE=m('pe',R/'experiments/stage11/possibility/v1.3/possibility_engine_v13.py');CE=m('ce',R/'experiments/stage12/constraint/v1.3/constraint_engine_v13.py');KE=m('ke',R/'experiments/stage13/consequence/v1.3/consequence_engine_v13.py');E=m('e',H/'evidence_engine_v13.py');V=m('v',H/'verify_evidence_v13.py');G=json.loads((R/'experiments/stage10/gap/v1.1/run-v1.1/GAP-STATE-v1.1.json').read_text());REAL=json.loads((R/'experiments/stage9/recorded-reality-run-2/typed-semantic-v1.0/run-v1.0/RUN2-TYPED-SEMANTIC-RESULT-v1.0.json').read_text());P=PE.derive(G);C=CE.derive(P,REAL);K=KE.derive(P,C,G)
class T(unittest.TestCase):
 def setUp(self):self.s=E.derive(P,C,K,G)
 def red(self,fn):x=copy.deepcopy(self.s);fn(x);self.assertTrue(V.verify(x,P,C,K,G))
 def test_positive(self):self.assertFalse(V.verify(self.s,P,C,K,G))
 def test_overgrade(self):self.red(lambda x:x['possibility_grades'][0].__setitem__('grade','ESTABLISHED_SOLUTION'))
 def test_claim(self):self.red(lambda x:x['material_claims'].append({'claim_id':'FORGED'}))
 def test_count(self):self.red(lambda x:x.__setitem__('claim_count',999))
 def test_grade_counts(self):self.red(lambda x:x['grade_counts'].__setitem__('UNDETERMINED',0))
 def test_provenance(self):self.red(lambda x:x['material_claims'][0].__setitem__('source_sha256','0'*64))
 def test_modality(self):self.red(lambda x:x.__setitem__('stage_verdict','SOLUTION_PROVEN'))
 def test_nonclaim(self):self.red(lambda x:x['non_claims'].__setitem__(0,'SOLUTION_EXISTS'))
if __name__=='__main__':unittest.main()
