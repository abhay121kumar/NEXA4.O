import copy,importlib.util,json,re,unittest
from pathlib import Path
H=Path(__file__).resolve().parent;R=H.parents[3]
def m(n,f):s=importlib.util.spec_from_file_location(n,H/f);x=importlib.util.module_from_spec(s);s.loader.exec_module(x);return x
E=m('a15e','authority_engine_v11.py');V=m('a15v','verify_authority_v11.py');T=(R/'docs/research/purpose-to-reality/OWNER-DIRECTION-MACHINE-STAGE-EXECUTION-v2-2026-08-29.md').read_text();P=json.loads((R/'experiments/stage11/possibility/v1.1/run-v1.1/POSSIBILITY-STATE-v1.1.json').read_text());D=json.loads((R/'experiments/stage14/evidence/v1.1/run-v1.1/EVIDENCE-STATE-v1.1.json').read_text())
class X(unittest.TestCase):
 def test_positive(self):self.assertEqual([],V.verify(E.derive(T,P,D),T,P,D))
 def test_arbitrary_holder_rejected(self):
  s=E.derive(T,P,D);s['authority_records'][0]['holder']='STRANGER';self.assertTrue(V.verify(s,T,P,D))
 def test_extra_scope_rejected(self):
  s=E.derive(T,P,D);s['authority_records'][0]['scope'].append('RELEASE');self.assertTrue(V.verify(s,T,P,D))
 def test_hash_only_record_rejected(self):
  s=E.derive(T,P,D);s['authority_records'].append({'authority_id':'FAKE','basis_document':{'sha256':'A'*64}});self.assertTrue(V.verify(s,T,P,D))
 def test_quote_mutation_refused(self):
  mutated=re.sub(r'final gate is an owner\s+decision','final gate is a machine decision',T,flags=re.I)
  self.assertNotEqual(T,mutated)
  with self.assertRaises(E.AuthorityV11Error):E.derive(mutated,P,D)
 def test_stage17_holder_not_inferred(self):self.assertEqual('NOT_ESTABLISHED',E.derive(T,P,D)['authority_records'][1]['holder'])
 def test_no_route_authority_inferred(self):self.assertTrue(all(x['authority_state']=='NOT_EVALUABLE_UNTIL_ACTION_IS_SPECIFIED' for x in E.derive(T,P,D)['per_possibility_coverage']))
 def test_decision_not_recorded(self):self.assertTrue(all(x['decision_state']=='NO_DECISION_RECORDED' for x in E.derive(T,P,D)['per_possibility_coverage']))
if __name__=='__main__':unittest.main()
