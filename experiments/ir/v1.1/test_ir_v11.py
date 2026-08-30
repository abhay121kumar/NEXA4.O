import copy,importlib.util,unittest
from pathlib import Path
H=Path(__file__).resolve().parent;R=H.parents[2]
def mod(n,p):s=importlib.util.spec_from_file_location(n,p);m=importlib.util.module_from_spec(s);s.loader.exec_module(m);return m
IR=mod('irv',H/'verify_ir_v11.py')
class T(unittest.TestCase):
 def setUp(self):self.s=IR.load_states(R);self.v={k:IR.load_module(R,k) for k in IR.VERIFIERS};self.gov=(R/IR.GOVERNANCE).read_text(encoding='utf-8')
 def test_real_chain(self):self.assertTrue(all(x['result']=='PASS' for x in IR.evaluate(R,self.s)))
 def test_authored_teleported_possibility_rejected(self):
  x=copy.deepcopy(self.s['possibility']);x['records'].append({'possibility_id':'P11-TELEPORTED','operator':'GAP_CLOSURE_WORK_REQUIRED','method':'build it'});self.assertTrue(self.v['possibility'].verify(x,self.s['gap']))
 def test_hash_authenticity_cannot_prove_constraint_semantics(self):
  x=copy.deepcopy(self.s['constraint']);x['constraints'].append({'constraint_id':'C12-FORGED','possibility_id':self.s['possibility']['records'][0]['possibility_id'],'type':'PRESERVE_UNDETERMINED_STATUS','proof':{'assertion_id':'AUTHENTIC-HASH','observed_verdict':'SUPPORTED','rule':'FORGED'}});self.assertTrue(self.v['constraint'].verify(x,self.s['possibility'],self.s['reality']))
 def test_arbitrary_consequence_rejected(self):
  x=copy.deepcopy(self.s['consequence']);x['consequences'][0]['effect']='ENGINE_WILL_WORK';self.assertTrue(self.v['consequence'].verify(x,self.s['possibility'],self.s['constraint'],self.s['gap']))
 def test_overgraded_evidence_rejected(self):
  x=copy.deepcopy(self.s['evidence']);x['possibility_grades'][0]['grade']='ESTABLISHED_SOLUTION';self.assertTrue(self.v['evidence'].verify(x,self.s['possibility'],self.s['constraint'],self.s['consequence'],self.s['gap']))
 def test_identity_role_scope_authority_forgery_rejected(self):
  x=copy.deepcopy(self.s['authority']);x['authority_records'].append({'authority_id':'X','holder':'MANUFACTURER','role':'RELEASE_AUTHORITY','scope':['ALL'],'status':'GRANTED_BY_IDENTITY'});self.assertTrue(self.v['authority'].verify(x,self.gov,self.s['possibility'],self.s['evidence']))
 def test_forged_direction_rejected(self):
  x=copy.deepcopy(self.s['direction']);x['routes'][0]['state']='ACCOUNTABLE_DIRECTION';x['routes'][0]['gates']=[];self.assertTrue(self.v['direction'].verify(x,self.s['possibility'],self.s['evidence'],self.s['authority'],self.s['consequence']))
 def test_stage11_smuggle_rejected_by_stage12(self):
  p=copy.deepcopy(self.s['possibility']);p['records'][0]['basis']={'reality_assertions':[],'capability_claims':[]};self.assertTrue(self.v['constraint'].verify(self.s['constraint'],p,self.s['reality']))
 def test_stage12_smuggle_rejected_by_stage13_and_14(self):
  c=copy.deepcopy(self.s['constraint']);c['constraints'][0]['type']='MISSING_BASIS';self.assertTrue(self.v['consequence'].verify(self.s['consequence'],self.s['possibility'],c,self.s['gap']));self.assertTrue(self.v['evidence'].verify(self.s['evidence'],self.s['possibility'],c,self.s['consequence'],self.s['gap']))
 def test_stage13_smuggle_rejected_by_stage14_and_16(self):
  k=copy.deepcopy(self.s['consequence']);k['consequences'][0]['effect']='ARBITRARY';self.assertTrue(self.v['evidence'].verify(self.s['evidence'],self.s['possibility'],self.s['constraint'],k,self.s['gap']));self.assertTrue(self.v['direction'].verify(self.s['direction'],self.s['possibility'],self.s['evidence'],self.s['authority'],k))
 def test_stage14_smuggle_rejected_by_stage15_and_16(self):
  e=copy.deepcopy(self.s['evidence']);e['possibility_grades'][0]['grade']='ESTABLISHED_SOLUTION';self.assertTrue(self.v['authority'].verify(self.s['authority'],self.gov,self.s['possibility'],e));self.assertTrue(self.v['direction'].verify(self.s['direction'],self.s['possibility'],e,self.s['authority'],self.s['consequence']))
 def test_stage15_smuggle_rejected_by_stage16(self):
  a=copy.deepcopy(self.s['authority']);a['per_possibility_coverage'][0]['authority_state']='AUTHORITY_GRANTED_FOR_ACTION';self.assertTrue(self.v['direction'].verify(self.s['direction'],self.s['possibility'],self.s['evidence'],a,self.s['consequence']))
if __name__=='__main__':unittest.main()
