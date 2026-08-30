import copy,importlib.util,json,unittest
from pathlib import Path
H=Path(__file__).resolve().parent;R=H.parents[2]
def m(n,p):s=importlib.util.spec_from_file_location(n,p);x=importlib.util.module_from_spec(s);s.loader.exec_module(x);return x
IR=m('ir',H/'verify_ir_v13.py');C=json.loads((H/'IR-CONTRACT-v1.3.json').read_text());S=IR.load(R,C);V={k:IR.m(R,k) for k in IR.VP}
class T(unittest.TestCase):
 def test_real(self):self.assertTrue(all(x['result']=='PASS' for x in IR.verify(R,C,S)))
 def test_stage11_to_12(self):
  p=copy.deepcopy(S['possibility']);p['coverage']['evidence_derived_existing_solution']=True;self.assertTrue(V['possibility'].verify(p,S['gap']));self.assertTrue(V['constraint'].verify(S['constraint'],p,S['reality']))
 def test_stage12_to_13(self):
  c=copy.deepcopy(S['constraint']);c['constraints'][0]['type']='MISSING_BASIS';self.assertTrue(V['constraint'].verify(c,S['possibility'],S['reality']));self.assertTrue(V['consequence'].verify(S['consequence'],S['possibility'],c,S['gap']))
 def test_stage13_to_14(self):
  k=copy.deepcopy(S['consequence']);k['consequences'][0]['effect']='ENGINE_WORKS';self.assertTrue(V['consequence'].verify(k,S['possibility'],S['constraint'],S['gap']));self.assertTrue(V['evidence'].verify(S['evidence'],S['possibility'],S['constraint'],k,S['gap']))
 def test_stage14_to_15(self):
  e=copy.deepcopy(S['evidence']);e['possibility_grades'][0]['grade']='ESTABLISHED_SOLUTION';self.assertTrue(V['evidence'].verify(e,S['possibility'],S['constraint'],S['consequence'],S['gap']));self.assertTrue(V['authority'].verify(S['authority'],S['governance'],S['possibility'],e))
 def test_stage15_to_16(self):
  a=copy.deepcopy(S['authority']);a['per_possibility_coverage'][0]['authority_state']='AUTHORITY_GRANTED_FOR_ACTION';self.assertTrue(V['authority'].verify(a,S['governance'],S['possibility'],S['evidence']));self.assertTrue(V['direction'].verify(S['direction'],S['possibility'],S['evidence'],a,S['consequence']))
 def test_direction_summary(self):
  d=copy.deepcopy(S['direction']);d['terminal_residual_code']='SOLUTION_ESTABLISHED';self.assertTrue(V['direction'].verify(d,S['possibility'],S['evidence'],S['authority'],S['consequence']))
 def test_arbitrary_top_level(self):
  for name,args in [('possibility',(S['gap'],)),('constraint',(S['possibility'],S['reality'])),('consequence',(S['possibility'],S['constraint'],S['gap'])),('evidence',(S['possibility'],S['constraint'],S['consequence'],S['gap'])),('authority',(S['governance'],S['possibility'],S['evidence'])),('direction',(S['possibility'],S['evidence'],S['authority'],S['consequence']))]:
   x=copy.deepcopy(S[name]);x['advice']='BUILD NOW';self.assertTrue(V[name].verify(x,*args),name)
if __name__=='__main__':unittest.main()
