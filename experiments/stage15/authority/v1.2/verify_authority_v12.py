from __future__ import annotations
import hashlib,re
RUNTIME={'generated_at_utc','controls_freeze_sha256','independent_verification'}
def n(t):return ' '.join(t.split())
def h(t):return hashlib.sha256(t.encode()).hexdigest().upper()
def expected(text,p,e):
 t=n(text);gate=re.search(r'The current foundation programme stops after `IR-C` has run and its result is recorded[^.]*\. The owner then makes one explicit decision: build the bounded product slice, perform one named revision, defer, or stop\.',t,re.I);safety=re.search(r'P2R-10 requires separate authorization because acting on reality introduces a new safety and responsibility boundary\.',t,re.I)
 if not gate or not safety:raise ValueError('exact authority basis absent')
 gq=gate.group(0);sq=safety.group(0);records=[{'authority_id':'A15-PROGRAMME-TERMINAL-GATE','holder_role':'OWNER','role':'PROGRAMME_TERMINAL_DECISION_HOLDER','status':'DECISION_REQUIRED_NOT_YET_RECORDED','scope':['POST_IR_C_PROGRAMME_CHOICE'],'time_boundary':'AFTER_IR_C_RESULT_RECORDED','derivation':{'quote':gq,'quote_sha256':h(gq),'captured_options':['BUILD_BOUNDED_PRODUCT_SLICE','ONE_NAMED_REVISION','DEFER','STOP'],'rule':'EXACT_POST_IR_C_OWNER_DECISION'}},{'authority_id':'A15-P2R10-SEPARATE-AUTHORIZATION','holder_role':'NOT_ESTABLISHED','role':'P2R10_AUTHORIZER_NOT_ESTABLISHED','status':'REQUIRED_NOT_GRANTED','scope':[],'time_boundary':'NOT_APPLICABLE','derivation':{'quote':sq,'quote_sha256':h(sq),'captured_boundary':['SAFETY','RESPONSIBILITY'],'rule':'EXACT_P2R10_SEPARATE_AUTHORIZATION_REQUIRED'}}]
 grades={x['possibility_id']:x['grade'] for x in e['possibility_grades']};cov=[]
 for x in p['records']:
  if x['role']!='context':cov.append({'possibility_id':x['possibility_id'],'operator':x['operator'],'evidence_grade':grades[x['possibility_id']],'action_specification':'NOT_IDENTIFIED','authority_state':'NOT_EVALUABLE_UNTIL_ACTION_IS_SPECIFIED','decision_state':'NO_DECISION_RECORDED'})
 return {'schema_version':'stage15-authority-state-v1.2','stage_verdict':'DEMONSTRATED','authority_records':records,'record_count':len(records),'per_possibility_coverage':cov,'non_claims':['IDENTITY_IS_NOT_AUTHORITY','PROGRAMME_GATE_AUTHORITY_IS_NOT_ROUTE_ACTION_AUTHORITY','NO_P2R10_AUTHORIZATION_GRANTED']}
def verify(s,t,p,e):return [] if {a:b for a,b in s.items() if a not in RUNTIME}==expected(t,p,e) else ['complete semantic state differs from exact authority derivation']
