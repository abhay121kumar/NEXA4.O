from __future__ import annotations
import hashlib,json
RUNTIME={'generated_at_utc','controls_freeze_sha256','independent_verification'}
def h(v):return hashlib.sha256(json.dumps(v,sort_keys=True,separators=(',',':')).encode()).hexdigest().upper()
def expected(p,r):
 a={x['assertion_id']:x for x in r['assertions']};out=[]
 for x in p['records']:
  if x['role']!='candidate':continue
  pid=x['possibility_id'];b=x['basis']
  for aid in b.get('reality_assertions',[]):
   v=a[aid]['evidence_verdict']
   if v in {'UNDETERMINED_SEMANTIC_PRESENCE','LEGAL_ACCESS_STATUS_UNDETERMINED'}:out.append({'constraint_id':f'C12-{pid}-{aid}','possibility_id':pid,'type':'PRESERVE_UNDETERMINED_STATUS','proof':{'assertion_id':aid,'observed_verdict':v,'rule':'UNDETERMINED_INPUT_CANNOT_SUPPORT_DETERMINATE_ROUTE'}})
  for c in b.get('capability_claims',[]):out.append({'constraint_id':f"C12-{pid}-{c['claim']}",'possibility_id':pid,'type':'CAPABILITY_UNDEMONSTRATED','proof':{'claim':c['claim'],'evidenced':c['evidenced'],'required':c['required'],'status':c['status']}})
  if not b.get('reality_assertions') and not b.get('capability_claims'):out.append({'constraint_id':f'C12-{pid}-MISSING-BASIS','possibility_id':pid,'type':'MISSING_BASIS','proof':{'antecedent_trace_sha256':x['derivation']['antecedent_trace_sha256'],'rule':'EMPTY_PROMOTED_BASIS_REMAINS_UNDERDETERMINED'}})
  if 'METHOD_IDENTIFIED' in x['non_claims']:out.append({'constraint_id':f'C12-{pid}-METHOD','possibility_id':pid,'type':'METHOD_NOT_IDENTIFIED','proof':{'possibility_id':pid,'source_non_claim':'METHOD_IDENTIFIED'}})
 out.sort(key=lambda z:z['constraint_id']);return {'schema_version':'stage12-constraint-state-v1.3','stage_verdict':'UNDERDETERMINED','constraints':out,'constraint_count':len(out),'quantitative_relations':[],'residual_codes':['NO_PURPOSE_BOUND_FORMULA','NO_PROMOTED_PHYSICS_OR_COMPATIBILITY_RULE'],'source_state_hashes':{'possibility':h(p),'reality':h(r)},'non_claims':['NO_GOVERNANCE_HASH_AS_SEMANTIC_PROVENANCE','NO_INVENTED_MATHEMATICS_OR_PHYSICS']}
def verify(s,p,r):return [] if {k:v for k,v in s.items() if k not in RUNTIME}==expected(p,r) else ['complete semantic state differs from independent derivation']
