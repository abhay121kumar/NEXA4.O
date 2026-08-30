import copy,importlib.util,json,unittest
from pathlib import Path
H=Path(__file__).resolve().parent;R=H.parents[3]
def m(n,f):s=importlib.util.spec_from_file_location(n,H/f);x=importlib.util.module_from_spec(s);s.loader.exec_module(x);return x
E=m('e14e','evidence_engine_v11.py');V=m('e14v','verify_evidence_v11.py')
P=json.loads((R/'experiments/stage11/possibility/v1.1/run-v1.1/POSSIBILITY-STATE-v1.1.json').read_text());C=json.loads((R/'experiments/stage12/constraint/v1.1/run-v1.1/CONSTRAINT-STATE-v1.1.json').read_text());K=json.loads((R/'experiments/stage13/consequence/v1.1/run-v1.1/CONSEQUENCE-STATE-v1.1.json').read_text());G=json.loads((R/'experiments/stage10/gap/v1.1/run-v1.1/GAP-STATE-v1.1.json').read_text())
class T(unittest.TestCase):
 def test_positive(self):self.assertEqual([],V.verify(E.derive(P,C,K,G),P,C,K,G))
 def test_arbitrary_claim_rejected(self):
  s=E.derive(P,C,K,G);s['material_claims'].append({'claim_id':'FAKE'});self.assertTrue(V.verify(s,P,C,K,G))
 def test_self_selected_evidence_rejected(self):
  s=E.derive(P,C,K,G);s['material_claims'][0]['attached_evidence']='R2A-001';self.assertTrue(V.verify(s,P,C,K,G))
 def test_overgrade_rejected(self):
  s=E.derive(P,C,K,G);next(x for x in s['possibility_grades'] if x['grade']=='UNDETERMINED')['grade']='ESTABLISHED_SOLUTION';self.assertTrue(V.verify(s,P,C,K,G))
 def test_dropped_constraint_rejected(self):
  s=E.derive(P,C,K,G);s['possibility_grades'][0]['constraint_ids']=[];self.assertTrue(V.verify(s,P,C,K,G))
 def test_upstream_mutation_changes_claim_hash(self):
  c=copy.deepcopy(C);c['constraints'][0]['proof']['rule']='FAKE';self.assertNotEqual(E.derive(P,C,K,G)['material_claims'],E.derive(P,c,K,G)['material_claims'])
 def test_all_candidates_undetermined(self):
  s=E.derive(P,C,K,G);self.assertTrue(all(x['grade']=='UNDETERMINED' for x in s['possibility_grades'] if next(p for p in P['records'] if p['possibility_id']==x['possibility_id'])['role']=='candidate'))
 def test_no_free_prose_claims(self):self.assertFalse(any('statement' in x for x in E.derive(P,C,K,G)['material_claims']))
if __name__=='__main__':unittest.main()
