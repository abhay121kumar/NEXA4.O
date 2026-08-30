from __future__ import annotations
def expected(p,e,a,k):
 grades={x['possibility_id']:x for x in e['possibility_grades']};cov={x['possibility_id']:x for x in a['per_possibility_coverage']};eff={}
 for x in k['consequences']:eff.setdefault(x['possibility_id'],[]).append(x['effect'])
 out=[]
 for r in p['records']:
  pid=r['possibility_id']
  if r['role']=='context':out.append({'possibility_id':pid,'state':'NO_INTERVENTION_CONTEXT','gates':[],'effects':sorted(eff.get(pid,[]))});continue
  g=grades[pid];c=cov[pid];gates=[]
  if g['grade']!='ESTABLISHED_SOLUTION':gates.append({'type':'EVIDENCE_UNDETERMINED','observed':g['grade']})
  if c['action_specification']!='IDENTIFIED':gates.append({'type':'METHOD_NOT_IDENTIFIED','observed':c['action_specification']})
  if c['authority_state']!='AUTHORITY_GRANTED_FOR_ACTION':gates.append({'type':'AUTHORITY_NOT_EVALUABLE','observed':c['authority_state']})
  if c['decision_state']!='DECISION_RECORDED':gates.append({'type':'DECISION_NOT_RECORDED','observed':c['decision_state']})
  out.append({'possibility_id':pid,'state':'ACCOUNTABLE_DIRECTION' if not gates else 'HOLD','gates':gates,'effects':sorted(eff.get(pid,[]))})
 return sorted(out,key=lambda x:x['possibility_id'])
def verify(state,p,e,a,k):
 fail=[];r=expected(p,e,a,k)
 if state.get('routes')!=r:fail.append('routes differ')
 overall='ACCOUNTABLE_DIRECTION' if any(x['state']=='ACCOUNTABLE_DIRECTION' for x in r) else 'HOLD'
 if state.get('overall_result')!=overall:fail.append('overall differs')
 forbidden={'recommendation','rank','score','selected','proceed'}
 if forbidden.intersection(state):fail.append('authored decision field')
 return fail
