from __future__ import annotations
import hashlib,json
RULES={
"PRESERVE_UNDETERMINED_STATUS":("UNDETERMINED_STATUS_ENTAILS_NONDETERMINATE_ROUTE","ROUTE_CANNOT_BE_DETERMINATE"),
"MISSING_BASIS":("MISSING_BASIS_ENTAILS_UNSUPPORTED_ROUTE","ROUTE_LACKS_BASIS"),
"CAPABILITY_UNDEMONSTRATED":("UNDEMONSTRATED_CAPABILITY_ENTAILS_UNESTABLISHED_RESULT","CAPABILITY_RESULT_NOT_ESTABLISHED"),
"METHOD_NOT_IDENTIFIED":("NO_METHOD_ENTAILS_NO_ACTIONABLE_METHOD","NO_INTERVENTION_METHOD_AVAILABLE")}
class ConsequenceV11Error(ValueError):pass
def h(v):return hashlib.sha256(json.dumps(v,sort_keys=True,separators=(",",":")).encode()).hexdigest().upper()
def assertion_dims(gap):
 d={}
 for dim,row in gap['results'].items():
  for aid in row['trace'].get('reality_assertions',[]):d.setdefault(aid,dim)
 return d
def derive(possibility,constraints,gap):
 pids={p['possibility_id']:p for p in possibility['records']};dims=assertion_dims(gap);out=[];edges=[]
 for c in constraints['constraints']:
  pid=c['possibility_id']
  if pid not in pids:raise ConsequenceV11Error('constraint possibility absent')
  if c['type'] not in RULES:raise ConsequenceV11Error('unknown constraint type')
  rule,effect=RULES[c['type']];edge=f"E13-{pid}--bounded_by--{c['constraint_id']}";edges.append({'edge_id':edge,'from':pid,'to':c['constraint_id'],'type':'BOUNDED_BY'})
  aid=c['proof'].get('assertion_id');origin=dims.get(aid);own=pids[pid]['dimension_id'];surprise=origin is not None and origin!=own
  out.append({'consequence_id':f"K13-{c['constraint_id']}",'possibility_id':pid,'constraint_id':c['constraint_id'],'effect':effect,'derivation':{'rule':rule,'constraint_sha256':h(c),'edge_id':edge},'responsible_surprise':surprise,'surprise_proof':{'possibility_dimension':own,'constraint_origin_dimension':origin} if surprise else None})
 out.sort(key=lambda x:x['consequence_id']);edges.sort(key=lambda x:x['edge_id']);surprises=sum(x['responsible_surprise'] for x in out)
 return {'schema_version':'stage13-consequence-state-v1.1','stage_verdict':'DEMONSTRATED' if surprises else 'UNDERDETERMINED','graph':{'edges':edges,'graph_sha256':h(edges)},'consequences':out,'consequence_count':len(out),'surprise_count':surprises,'residual':None if surprises else 'NO_CROSS_DIMENSION_RECORDED_RELATION_SUPPORTS_A_RESPONSIBLE_SURPRISE','boundaries':['logical constraint effects only','no physical prediction','no authored implication prose','impact complete only over this graph version']}
def remove_edge_and_rederive(possibility,constraints,gap,consequence):
 import copy
 c=copy.deepcopy(constraints);c['constraints']=[x for x in c['constraints'] if x['constraint_id']!=consequence['constraint_id']]
 ids={x['consequence_id'] for x in derive(possibility,c,gap)['consequences']}
 return consequence['consequence_id'] not in ids
