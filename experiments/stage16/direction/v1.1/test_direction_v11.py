import copy,importlib.util,json,unittest
from pathlib import Path
H=Path(__file__).resolve().parent;R=H.parents[3]
def m(n,f):s=importlib.util.spec_from_file_location(n,H/f);x=importlib.util.module_from_spec(s);s.loader.exec_module(x);return x
E=m('d16e','direction_engine_v11.py');V=m('d16v','verify_direction_v11.py')
P=json.loads((R/'experiments/stage11/possibility/v1.1/run-v1.1/POSSIBILITY-STATE-v1.1.json').read_text());D=json.loads((R/'experiments/stage14/evidence/v1.1/run-v1.1/EVIDENCE-STATE-v1.1.json').read_text());A=json.loads((R/'experiments/stage15/authority/v1.1/run-v1.1/AUTHORITY-STATE-v1.1.json').read_text());K=json.loads((R/'experiments/stage13/consequence/v1.1/run-v1.1/CONSEQUENCE-STATE-v1.1.json').read_text())
class T(unittest.TestCase):
 def test_positive_hold(self):
  s=E.derive(P,D,A,K);self.assertEqual('HOLD',s['overall_result']);self.assertEqual([],V.verify(s,P,D,A,K))
 def test_arbitrary_route_rejected(self):
  s=E.derive(P,D,A,K);s['routes'].append({'possibility_id':'FAKE','state':'ACCOUNTABLE_DIRECTION','gates':[],'effects':[]});self.assertTrue(V.verify(s,P,D,A,K))
 def test_forged_direction_rejected(self):
  s=E.derive(P,D,A,K);next(x for x in s['routes'] if x['state']=='HOLD')['state']='ACCOUNTABLE_DIRECTION';self.assertTrue(V.verify(s,P,D,A,K))
 def test_dropped_gate_rejected(self):
  s=E.derive(P,D,A,K);next(x for x in s['routes'] if x['state']=='HOLD')['gates']=[];self.assertTrue(V.verify(s,P,D,A,K))
 def test_final_gate_authority_not_route_authority(self):self.assertTrue(all(x['state']!='ACCOUNTABLE_DIRECTION' for x in E.derive(P,D,A,K)['routes']))
 def test_free_recommendation_rejected(self):
  s=E.derive(P,D,A,K);s['recommendation']='BUILD';self.assertTrue(V.verify(s,P,D,A,K))
 def test_cross_stage_overgrade_changes_but_cannot_proceed_alone(self):
  d=copy.deepcopy(D);next(x for x in d['possibility_grades'] if x['grade']=='UNDETERMINED')['grade']='ESTABLISHED_SOLUTION';self.assertEqual('HOLD',E.derive(P,d,A,K)['overall_result'])
 def test_all_candidate_gates_complete(self):self.assertTrue(all(len(x['gates'])==4 for x in E.derive(P,D,A,K)['routes'] if x['state']=='HOLD'))
if __name__=='__main__':unittest.main()
