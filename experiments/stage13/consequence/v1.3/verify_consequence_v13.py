from __future__ import annotations
import hashlib,json
RUNTIME={'generated_at_utc','controls_freeze_sha256','independent_verification'};M={'PRESERVE_UNDETERMINED_STATUS':('UNDETERMINED_STATUS_ENTAILS_NONDETERMINATE_ROUTE','ROUTE_CANNOT_BE_DETERMINATE'),'MISSING_BASIS':('MISSING_BASIS_ENTAILS_UNSUPPORTED_ROUTE','ROUTE_LACKS_BASIS'),'CAPABILITY_UNDEMONSTRATED':('UNDEMONSTRATED_CAPABILITY_ENTAILS_UNESTABLISHED_RESULT','CAPABILITY_RESULT_NOT_ESTABLISHED'),'METHOD_NOT_IDENTIFIED':('NO_METHOD_ENTAILS_NO_ACTIONABLE_METHOD','NO_INTERVENTION_METHOD_AVAILABLE')}
def h(v):return hashlib.sha256(json.dumps(v,sort_keys=True,separators=(',',':')).encode()).hexdigest().upper()
def expected(p,c,g):
 ps={x['possibility_id']:x for x in p['records']};dims={}
 for d,r in g['results'].items():
  for aid in r['trace'].get('reality_assertions',[]):dims.setdefault(aid,d)
 out=[];edges=[]
 for x in c['constraints']:
  rule,effect=M[x['type']];pid=x['possibility_id'];edge=f"E13-{pid}--bounded_by--{x['constraint_id']}";origin=dims.get(x['proof'].get('assertion_id'));own=ps[pid]['dimension_id'];sur=origin is not None and origin!=own
  edges.append({'edge_id':edge,'from':pid,'to':x['constraint_id'],'type':'BOUNDED_BY'});out.append({'consequence_id':f"K13-{x['constraint_id']}",'possibility_id':pid,'constraint_id':x['constraint_id'],'effect':effect,'derivation':{'rule':rule,'constraint_sha256':h(x),'edge_id':edge},'responsible_surprise':sur,'surprise_proof':{'possibility_dimension':own,'constraint_origin_dimension':origin} if sur else None})
 out.sort(key=lambda z:z['consequence_id']);edges.sort(key=lambda z:z['edge_id']);n=sum(x['responsible_surprise'] for x in out)
 return {'schema_version':'stage13-consequence-state-v1.3','stage_verdict':'DEMONSTRATED' if n else 'UNDERDETERMINED','graph':{'edges':edges,'graph_sha256':h(edges)},'consequences':out,'consequence_count':len(out),'surprise_count':n,'residual_codes':[] if n else ['NO_CROSS_DIMENSION_RECORDED_RELATION_SUPPORTS_RESPONSIBLE_SURPRISE'],'non_claims':['NO_PHYSICAL_PREDICTION','NO_WORLD_COMPLETE_IMPACT']}
def verify(s,p,c,g):return [] if {k:v for k,v in s.items() if k not in RUNTIME}==expected(p,c,g) else ['complete semantic state differs from independent derivation']
