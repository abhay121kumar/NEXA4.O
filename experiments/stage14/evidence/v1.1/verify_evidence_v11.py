from __future__ import annotations
import hashlib,json
def h(v):return hashlib.sha256(json.dumps(v,sort_keys=True,separators=(",",":")).encode()).hexdigest().upper()
def expected(possibility,constraints,consequences,gap):
 cs={};ks={}
 for c in constraints['constraints']:cs.setdefault(c['possibility_id'],[]).append(c)
 for k in consequences['consequences']:ks.setdefault(k['possibility_id'],[]).append(k)
 rows=[];claims=[]
 for p in possibility['records']:
  pid=p['possibility_id'];pc=sorted(cs.get(pid,[]),key=lambda x:x['constraint_id']);pk=sorted(ks.get(pid,[]),key=lambda x:x['consequence_id'])
  if p['role']=='context':grade='ESTABLISHED_CONTEXT_ONLY';reasons=[{'type':'SATISFIED_GAP_CONTEXT','dimension_id':p['dimension_id'],'trace_sha256':h(gap['results'][p['dimension_id']]['trace'])}]
  else:grade='UNDETERMINED';reasons=[{'type':'CONSTRAINT','constraint_id':c['constraint_id'],'constraint_sha256':h(c)} for c in pc]
  for c in pc:claims.append({'claim_id':f"E14-{c['constraint_id']}",'possibility_id':pid,'kind':'CONSTRAINT_PROOF','source_id':c['constraint_id'],'source_sha256':h(c),'verdict':'SUPPORTED_AS_RECORDED_CONSTRAINT'})
  for k in pk:claims.append({'claim_id':f"E14-{k['consequence_id']}",'possibility_id':pid,'kind':'CONSEQUENCE_PROOF','source_id':k['consequence_id'],'source_sha256':h(k),'verdict':'SUPPORTED_AS_LOGICAL_EFFECT_ONLY'})
  rows.append({'possibility_id':pid,'grade':grade,'grade_reasons':reasons,'constraint_ids':[c['constraint_id'] for c in pc],'consequence_ids':[k['consequence_id'] for k in pk],'limits':['NOT_FEASIBILITY','NOT_SAFETY','NOT_AUTHORITY','NOT_ACTION']})
 return sorted(rows,key=lambda x:x['possibility_id']),sorted(claims,key=lambda x:x['claim_id'])
def verify(state,p,c,k,g):
 fail=[];er,ec=expected(p,c,k,g)
 if state.get('possibility_grades')!=er:fail.append('grades differ')
 if state.get('material_claims')!=ec:fail.append('claims differ')
 if any(x.get('grade') not in {'ESTABLISHED_CONTEXT_ONLY','UNDETERMINED'} for x in state.get('possibility_grades',[])):fail.append('overgrade')
 if any('statement' in x or 'attached_evidence' in x for x in state.get('material_claims',[])):fail.append('authored/self-selected claim')
 return fail
