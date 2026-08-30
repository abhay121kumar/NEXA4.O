import copy,importlib.util,json,unittest
from pathlib import Path
H=Path(__file__).resolve().parent; R=H.parents[3]
def m(n,f): s=importlib.util.spec_from_file_location(n,H/f);x=importlib.util.module_from_spec(s);s.loader.exec_module(x);return x
E=m('c12e','constraint_engine_v11.py');V=m('c12v','verify_constraint_v11.py')
P=json.loads((R/'experiments/stage11/possibility/v1.1/run-v1.1/POSSIBILITY-STATE-v1.1.json').read_text());Q=json.loads((R/'experiments/stage9/recorded-reality-run-2/typed-semantic-v1.0/run-v1.0/RUN2-TYPED-SEMANTIC-RESULT-v1.0.json').read_text())
class T(unittest.TestCase):
 def test_positive(self): self.assertEqual([],V.verify(E.derive(P,Q),P,Q))
 def test_arbitrary_constraint_rejected(self):
  s=E.derive(P,Q);s['constraints'].append({'constraint_id':'FAKE','possibility_id':P['records'][0]['possibility_id'],'type':'PRESERVE_UNDETERMINED_STATUS','proof':{}});self.assertTrue(V.verify(s,P,Q))
 def test_hash_only_provenance_rejected(self):
  s=E.derive(P,Q);s['constraints'][0]['governance_document']={'sha256':'A'*64};self.assertTrue(V.verify(s,P,Q))
 def test_free_statement_rejected(self):
  s=E.derive(P,Q);s['constraints'][0]['statement']='invented';self.assertTrue(V.verify(s,P,Q))
 def test_literal_formula_rejected(self):
  s=E.derive(P,Q);s['quantitative_relations']=[{'left':999999,'right':1}];self.assertTrue(V.verify(s,P,Q))
 def test_status_mutation_changes_proof(self):
  q=copy.deepcopy(Q);next(a for a in q['assertions'] if a['assertion_id']=='R2A-010')['evidence_verdict']='SUPPORTED_AS_SOURCE_LITERAL';self.assertNotEqual(E.derive(P,Q)['constraints'],E.derive(P,q)['constraints'])
 def test_smuggled_upstream_basis_rejected(self):
  s=E.derive(P,Q);s['constraints'][0]['proof']['assertion_id']='FAKE';self.assertTrue(V.verify(s,P,Q))
 def test_no_physics_claim(self): self.assertIn('NO_PURPOSE_BOUND_FORMULA',E.derive(P,Q)['residuals'])
if __name__=='__main__':unittest.main()
