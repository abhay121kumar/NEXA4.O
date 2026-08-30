from __future__ import annotations
import hashlib,json
RUNTIME={'generated_at_utc','controls_freeze_sha256','independent_verification'}
def h(v):return hashlib.sha256(json.dumps(v,sort_keys=True,separators=(',',':')).encode()).hexdigest().upper()
def expected(p,c,k,g):
 cs={};ks={}
 for x in c['constraints']:cs.setdefault(x['possibility_id'],[]).append(x)
 for x in k['consequences']:ks.setdefault(x['possibility_id'],[]).append(x)
 rows=[];claims=[]
 for x in p['records']:
  pid=x['possibility_id'];pc=sorted(cs.get(pid,[]),key=lambda z:z['constraint_id']);pk=sorted(ks.get(pid,[]),key=lambda z:z['consequence_id'])
  if x['role']=='context':grade='ESTABLISHED_CONTEXT_ONLY';reasons=[{'type':'SATISFIED_GAP_CONTEXT','dimension_id':x['dimension_id'],'trace_sha256':h(g['results'][x['dimension_id']]['trace'])}]
  else:grade='UNDETERMINED';reasons=[{'type':'CONSTRAINT','constraint_id':z['constraint_id'],'constraint_sha256':h(z)} for z in pc]
  for z in pc:claims.append({'claim_id':f"E14-{z['constraint_id']}",'possibility_id':pid,'kind':'CONSTRAINT_PROOF','source_id':z['constraint_id'],'source_sha256':h(z),'verdict':'SUPPORTED_AS_RECORDED_CONSTRAINT'})
  for z in pk:claims.append({'claim_id':f"E14-{z['consequence_id']}",'possibility_id':pid,'kind':'CONSEQUENCE_PROOF','source_id':z['consequence_id'],'source_sha256':h(z),'verdict':'SUPPORTED_AS_LOGICAL_EFFECT_ONLY'})
  rows.append({'possibility_id':pid,'grade':grade,'grade_reasons':reasons,'constraint_ids':[z['constraint_id'] for z in pc],'consequence_ids':[z['consequence_id'] for z in pk],'limits':['NOT_FEASIBILITY','NOT_SAFETY','NOT_AUTHORITY','NOT_ACTION']})
 rows.sort(key=lambda z:z['possibility_id']);claims.sort(key=lambda z:z['claim_id']);gc={q:sum(x['grade']==q for x in rows) for q in ['ESTABLISHED_CONTEXT_ONLY','UNDETERMINED']}
 return {'schema_version':'stage14-evidence-state-v1.3','stage_verdict':'DEMONSTRATED','possibility_grades':rows,'material_claims':claims,'claim_count':len(claims),'grade_counts':gc,'non_claims':['NO_SOLUTION_METHOD_ESTABLISHED','NO_FEASIBILITY_SAFETY_AUTHORITY_OR_ACTION_ESTABLISHED']}
def verify(s,p,c,k,g):return [] if {a:b for a,b in s.items() if a not in RUNTIME}==expected(p,c,k,g) else ['complete semantic state differs from independent derivation']
