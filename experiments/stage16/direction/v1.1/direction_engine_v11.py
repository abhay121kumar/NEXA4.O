from __future__ import annotations
class DirectionV11Error(ValueError):pass
def derive(possibility,evidence,authority,consequence):
 grades={x['possibility_id']:x for x in evidence['possibility_grades']};coverage={x['possibility_id']:x for x in authority['per_possibility_coverage']};effects={}
 for k in consequence['consequences']:effects.setdefault(k['possibility_id'],[]).append(k['effect'])
 routes=[]
 for p in possibility['records']:
  pid=p['possibility_id']
  if p['role']=='context':routes.append({'possibility_id':pid,'state':'NO_INTERVENTION_CONTEXT','gates':[],'effects':sorted(effects.get(pid,[]))});continue
  g=grades[pid];a=coverage[pid];gates=[]
  if g['grade']!='ESTABLISHED_SOLUTION':gates.append({'type':'EVIDENCE_UNDETERMINED','observed':g['grade']})
  if a['action_specification']!='IDENTIFIED':gates.append({'type':'METHOD_NOT_IDENTIFIED','observed':a['action_specification']})
  if a['authority_state']!='AUTHORITY_GRANTED_FOR_ACTION':gates.append({'type':'AUTHORITY_NOT_EVALUABLE','observed':a['authority_state']})
  if a['decision_state']!='DECISION_RECORDED':gates.append({'type':'DECISION_NOT_RECORDED','observed':a['decision_state']})
  state='ACCOUNTABLE_DIRECTION' if not gates else 'HOLD'
  routes.append({'possibility_id':pid,'state':state,'gates':gates,'effects':sorted(effects.get(pid,[]))})
 routes.sort(key=lambda x:x['possibility_id']);overall='ACCOUNTABLE_DIRECTION' if any(x['state']=='ACCOUNTABLE_DIRECTION' for x in routes) else 'HOLD'
 return {'schema_version':'stage16-direction-state-v1.1','stage_verdict':'DEMONSTRATED','overall_result':overall,'routes':routes,'information_requests':[{'dimension_id':p['dimension_id'],'type':'RESOLVE_PROMOTED_UNDETERMINED_STATE'} for p in possibility['records'] if p['operator']=='EVIDENCE_RESOLUTION_REQUIRED'],'terminal_residual':'NO_EVIDENCE_DERIVED_SOLUTION_METHOD' if overall=='HOLD' else None,'boundaries':['no recommendation or ranking','HOLD is computed from proof states','final-gate ownership does not satisfy route authority or decision']}
