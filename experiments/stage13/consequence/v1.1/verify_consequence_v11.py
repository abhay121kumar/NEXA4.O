from __future__ import annotations
import hashlib,json
M={"PRESERVE_UNDETERMINED_STATUS":("UNDETERMINED_STATUS_ENTAILS_NONDETERMINATE_ROUTE","ROUTE_CANNOT_BE_DETERMINATE"),"MISSING_BASIS":("MISSING_BASIS_ENTAILS_UNSUPPORTED_ROUTE","ROUTE_LACKS_BASIS"),"CAPABILITY_UNDEMONSTRATED":("UNDEMONSTRATED_CAPABILITY_ENTAILS_UNESTABLISHED_RESULT","CAPABILITY_RESULT_NOT_ESTABLISHED"),"METHOD_NOT_IDENTIFIED":("NO_METHOD_ENTAILS_NO_ACTIONABLE_METHOD","NO_INTERVENTION_METHOD_AVAILABLE")}
def h(v):return hashlib.sha256(json.dumps(v,sort_keys=True,separators=(",",":")).encode()).hexdigest().upper()
def verify(state,possibility,constraints,gap):
 fail=[];p={x['possibility_id']:x for x in possibility['records']};dims={}
 for d,row in gap['results'].items():
  for aid in row['trace'].get('reality_assertions',[]):dims.setdefault(aid,d)
 exp=[]
 for c in constraints['constraints']:
  rule,effect=M[c['type']];pid=c['possibility_id'];edge=f"E13-{pid}--bounded_by--{c['constraint_id']}";origin=dims.get(c['proof'].get('assertion_id'));own=p[pid]['dimension_id'];sur=origin is not None and origin!=own
  exp.append({'consequence_id':f"K13-{c['constraint_id']}",'possibility_id':pid,'constraint_id':c['constraint_id'],'effect':effect,'derivation':{'rule':rule,'constraint_sha256':h(c),'edge_id':edge},'responsible_surprise':sur,'surprise_proof':{'possibility_dimension':own,'constraint_origin_dimension':origin} if sur else None})
 exp.sort(key=lambda x:x['consequence_id'])
 if state.get('consequences')!=exp:fail.append('consequences differ from independent derivation')
 if any('statement' in x for x in state.get('consequences',[])):fail.append('authored consequence prose')
 expected_surprises=sum(x['responsible_surprise'] for x in exp)
 if state.get('surprise_count')!=expected_surprises:fail.append('surprise count forged')
 if state.get('stage_verdict')!=('DEMONSTRATED' if expected_surprises else 'UNDERDETERMINED'):fail.append('stage verdict wrong')
 return fail
