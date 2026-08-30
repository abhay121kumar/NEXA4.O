from __future__ import annotations
RUNTIME={'generated_at_utc','controls_freeze_sha256','independent_verification'}
def expected(p,e,a,k):
 grades={x['possibility_id']:x for x in e['possibility_grades']};cov={x['possibility_id']:x for x in a['per_possibility_coverage']};eff={}
 for x in k['consequences']:eff.setdefault(x['possibility_id'],set()).add(x['effect'])
 routes=[]
 for x in p['records']:
  pid=x['possibility_id']
  if x['role']=='context':routes.append({'possibility_id':pid,'state':'NO_INTERVENTION_CONTEXT','gates':[],'effects':sorted(eff.get(pid,set()))});continue
  g=grades[pid];c=cov[pid];gates=[]
  if g['grade']!='ESTABLISHED_SOLUTION':gates.append({'type':'EVIDENCE_UNDETERMINED','observed':g['grade']})
  if c['action_specification']!='IDENTIFIED':gates.append({'type':'METHOD_NOT_IDENTIFIED','observed':c['action_specification']})
  if c['authority_state']!='AUTHORITY_GRANTED_FOR_ACTION':gates.append({'type':'AUTHORITY_NOT_EVALUABLE','observed':c['authority_state']})
  if c['decision_state']!='DECISION_RECORDED':gates.append({'type':'DECISION_NOT_RECORDED','observed':c['decision_state']})
  routes.append({'possibility_id':pid,'state':'ACCOUNTABLE_DIRECTION' if not gates else 'HOLD','gates':gates,'effects':sorted(eff.get(pid,set()))})
 routes.sort(key=lambda z:z['possibility_id']);overall='ACCOUNTABLE_DIRECTION' if any(x['state']=='ACCOUNTABLE_DIRECTION' for x in routes) else 'HOLD'
 return {'schema_version':'stage16-direction-state-v1.3','stage_verdict':'DEMONSTRATED','overall_result':overall,'routes':routes,'information_requests':[{'dimension_id':x['dimension_id'],'type':'RESOLVE_PROMOTED_UNDETERMINED_STATE'} for x in p['records'] if x['operator']=='EVIDENCE_RESOLUTION_REQUIRED'],'terminal_residual_code':'NO_EVIDENCE_DERIVED_SOLUTION_METHOD' if overall=='HOLD' else None,'non_claims':['NO_RECOMMENDATION_OR_RANKING','NO_PROGRAMME_GATE_AUTHORITY_AS_ROUTE_AUTHORITY','NO_DECISION_INFERRED_FROM_AUTHORITY']}
def verify(s,p,e,a,k):return [] if {q:w for q,w in s.items() if q not in RUNTIME}==expected(p,e,a,k) else ['complete semantic state differs from independent derivation']
