from __future__ import annotations
import hashlib,re
class AuthorityV11Error(ValueError):pass
def norm(text):return ' '.join(text.split())
def qhash(text):return hashlib.sha256(text.encode()).hexdigest().upper()
def derive(governance_text,possibility,evidence):
 text=norm(governance_text)
 final=re.search(r"the final gate is an (?P<holder>owner) (?P<action>decision)",text,re.I)
 safety=re.search(r"Stage 17 requires its own separate (?P<requirements>safety and execution) authorization",text,re.I)
 if not final or not safety:raise AuthorityV11Error('required exact authority words absent')
 fq=final.group(0);sq=safety.group(0)
 records=[
 {'authority_id':'A15-FINAL-GATE-OWNER','holder':final.group('holder').upper(),'role':'FINAL_GATE_DECISION_HOLDER','status':'GRANTED_BY_EXACT_WORDS','scope':['FINAL_GATE_DECISION'],'valid_time':'FROM_RECORDED_DIRECTION_UNTIL_SUPERSEDED','derivation':{'quote':fq,'quote_sha256':qhash(fq),'captured_holder':final.group('holder'),'captured_action':final.group('action'),'rule':'EXACT_FINAL_GATE_OWNER_DECISION'}},
 {'authority_id':'A15-STAGE17-AUTHORIZATION','holder':'NOT_ESTABLISHED','role':'STAGE17_SAFETY_EXECUTION_AUTHORIZER','status':'REQUIRED_NOT_GRANTED','scope':[],'valid_time':'NOT_APPLICABLE','derivation':{'quote':sq,'quote_sha256':qhash(sq),'captured_requirement':safety.group('requirements'),'rule':'EXACT_STAGE17_SEPARATE_AUTHORIZATION_REQUIRED'}}]
 coverage=[]
 grades={x['possibility_id']:x['grade'] for x in evidence['possibility_grades']}
 for p in possibility['records']:
  if p['role']=='context':continue
  coverage.append({'possibility_id':p['possibility_id'],'operator':p['operator'],'evidence_grade':grades[p['possibility_id']],'action_specification':'NOT_IDENTIFIED','authority_state':'NOT_EVALUABLE_UNTIL_ACTION_IS_SPECIFIED','decision_state':'NO_DECISION_RECORDED'})
 return {'schema_version':'stage15-authority-state-v1.1','stage_verdict':'DEMONSTRATED','authority_records':records,'record_count':len(records),'per_possibility_coverage':coverage,'boundaries':['only exact captured words create an authority record','no route has an identified action, so route-specific authority is not evaluable','final-gate authority is not build, release, acquisition, contact or Stage17 authority']}
