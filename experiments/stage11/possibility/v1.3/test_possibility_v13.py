import copy,importlib.util,json,unittest
from pathlib import Path
H=Path(__file__).resolve().parent;R=H.parents[3]
def m(n,p):s=importlib.util.spec_from_file_location(n,p);x=importlib.util.module_from_spec(s);s.loader.exec_module(x);return x
E=m('e',H/'possibility_engine_v13.py');V=m('v',H/'verify_possibility_v13.py');G=json.loads((R/'experiments/stage10/gap/v1.1/run-v1.1/GAP-STATE-v1.1.json').read_text())
class T(unittest.TestCase):
 def setUp(self):self.s=E.derive(G)
 def red(self,fn):x=copy.deepcopy(self.s);fn(x);self.assertTrue(V.verify(x,G))
 def test_positive(self):self.assertFalse(V.verify(self.s,G))
 def test_teleport(self):self.red(lambda x:x['records'].append({'possibility_id':'X'}))
 def test_coverage(self):self.red(lambda x:x['coverage'].__setitem__('evidence_derived_existing_solution',True))
 def test_residual(self):self.red(lambda x:x.__setitem__('residual_codes',['SOLUTION_EXISTS']))
 def test_count(self):self.red(lambda x:x.__setitem__('record_count',99))
 def test_operator(self):self.red(lambda x:x['records'][0].__setitem__('operator','BUILD'))
 def test_subject_basis(self):self.red(lambda x:x['records'][0]['basis'].__setitem__('reality_assertions',['OTHER']))
 def test_modality(self):self.red(lambda x:x.__setitem__('stage_verdict','DEMONSTRATED'))
if __name__=='__main__':unittest.main()
