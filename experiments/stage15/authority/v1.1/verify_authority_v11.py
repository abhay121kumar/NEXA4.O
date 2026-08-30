from __future__ import annotations
import hashlib,re
def n(t):return ' '.join(t.split())
def h(t):return hashlib.sha256(t.encode()).hexdigest().upper()
def expected(text,possibility,evidence):
 text=n(text);f=re.search(r"the final gate is an (?P<holder>owner) (?P<action>decision)",text,re.I);s=re.search(r"Stage 17 requires its own separate (?P<requirements>safety and execution) authorization",text,re.I)
 fq=f.group(0);sq=s.group(0);records=[{'authority_id':'A15-FINAL-GATE-OWNER','holder':f.group('holder').upper(),'role':'FINAL_GATE_DECISION_HOLDER','status':'GRANTED_BY_EXACT_WORDS','scope':['FINAL_GATE_DECISION'],'valid_time':'FROM_RECORDED_DIRECTION_UNTIL_SUPERSEDED','derivation':{'quote':fq,'quote_sha256':h(fq),'captured_holder':f.group('holder'),'captured_action':f.group('action'),'rule':'EXACT_FINAL_GATE_OWNER_DECISION'}},{'authority_id':'A15-STAGE17-AUTHORIZATION','holder':'NOT_ESTABLISHED','role':'STAGE17_SAFETY_EXECUTION_AUTHORIZER','status':'REQUIRED_NOT_GRANTED','scope':[],'valid_time':'NOT_APPLICABLE','derivation':{'quote':sq,'quote_sha256':h(sq),'captured_requirement':s.group('requirements'),'rule':'EXACT_STAGE17_SEPARATE_AUTHORIZATION_REQUIRED'}}]
 grades={x['possibility_id']:x['grade'] for x in evidence['possibility_grades']};coverage=[]
 for p in possibility['records']:
  if p['role']!='context':coverage.append({'possibility_id':p['possibility_id'],'operator':p['operator'],'evidence_grade':grades[p['possibility_id']],'action_specification':'NOT_IDENTIFIED','authority_state':'NOT_EVALUABLE_UNTIL_ACTION_IS_SPECIFIED','decision_state':'NO_DECISION_RECORDED'})
 return records,coverage
def verify(state,text,p,e):
 fail=[];r,c=expected(text,p,e)
 if state.get('authority_records')!=r:fail.append('authority records differ from quote derivation')
 if state.get('per_possibility_coverage')!=c:fail.append('coverage differs')
 forbidden={'basis_document','provenance_verified','consulted','external_action_permitted'}
 if any(forbidden.intersection(x) for x in state.get('authority_records',[])):fail.append('hash-only/authored authority field')
 return fail
