import copy,importlib.util,json,unittest
from pathlib import Path
H=Path(__file__).resolve().parent;R=H.parents[3]
def m(n,f):s=importlib.util.spec_from_file_location(n,H/f);x=importlib.util.module_from_spec(s);s.loader.exec_module(x);return x
E=m('k13e','consequence_engine_v11.py');V=m('k13v','verify_consequence_v11.py');P=json.loads((R/'experiments/stage11/possibility/v1.1/run-v1.1/POSSIBILITY-STATE-v1.1.json').read_text());C=json.loads((R/'experiments/stage12/constraint/v1.1/run-v1.1/CONSTRAINT-STATE-v1.1.json').read_text());G=json.loads((R/'experiments/stage10/gap/v1.1/run-v1.1/GAP-STATE-v1.1.json').read_text())
class T(unittest.TestCase):
 def test_positive(self):self.assertEqual([],V.verify(E.derive(P,C,G),P,C,G))
 def test_arbitrary_consequence_rejected(self):
  s=E.derive(P,C,G);s['consequences'].append(copy.deepcopy(s['consequences'][0]));s['consequences'][-1]['consequence_id']='ARBITRARY';self.assertTrue(V.verify(s,P,C,G))
 def test_authored_prose_rejected(self):
  s=E.derive(P,C,G);s['consequences'][0]['statement']='moon green';self.assertTrue(V.verify(s,P,C,G))
 def test_wrong_effect_rejected(self):
  s=E.derive(P,C,G);s['consequences'][0]['effect']='MAGIC';self.assertTrue(V.verify(s,P,C,G))
 def test_forged_surprise_rejected(self):
  s=E.derive(P,C,G);s['consequences'][0]['responsible_surprise']=True;self.assertTrue(V.verify(s,P,C,G))
 def test_edge_removal(self):
  s=E.derive(P,C,G);self.assertTrue(E.remove_edge_and_rederive(P,C,G,s['consequences'][0]))
 def test_constraint_mutation_changes_hash(self):
  c=copy.deepcopy(C);c['constraints'][0]['proof']['rule']='FAKE';self.assertNotEqual(E.derive(P,C,G)['consequences'],E.derive(P,c,G)['consequences'])
 def test_no_fake_responsible_surprise(self):self.assertEqual(0,E.derive(P,C,G)['surprise_count'])
if __name__=='__main__':unittest.main()
