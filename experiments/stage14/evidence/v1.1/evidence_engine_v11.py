from __future__ import annotations
import hashlib,json
class EvidenceV11Error(ValueError):pass
def h(v):return hashlib.sha256(json.dumps(v,sort_keys=True,separators=(",",":")).encode()).hexdigest().upper()
def derive(possibility,constraints,consequences,gap):
 cs={};ks={}
 for c in constraints['constraints']:cs.setdefault(c['possibility_id'],[]).append(c)
 for k in consequences['consequences']:ks.setdefault(k['possibility_id'],[]).append(k)
 rows=[];claims=[]
 for p in possibility['records']:
  pid=p['possibility_id'];pc=sorted(cs.get(pid,[]),key=lambda x:x['constraint_id']);pk=sorted(ks.get(pid,[]),key=lambda x:x['consequence_id'])
  if p['role']=='context':
   dim=gap['results'][p['dimension_id']]
   if dim['outcome']!='PURPOSE_ALREADY_SATISFIED':raise EvidenceV11Error('context not satisfied')
   grade='ESTABLISHED_CONTEXT_ONLY';reasons=[{'type':'SATISFIED_GAP_CONTEXT','dimension_id':p['dimension_id'],'trace_sha256':h(dim['trace'])}]
  else:
   if not pc:raise EvidenceV11Error('candidate without constraints')
   grade='UNDETERMINED';reasons=[{'type':'CONSTRAINT','constraint_id':c['constraint_id'],'constraint_sha256':h(c)} for c in pc]
  for c in pc:claims.append({'claim_id':f"E14-{c['constraint_id']}",'possibility_id':pid,'kind':'CONSTRAINT_PROOF','source_id':c['constraint_id'],'source_sha256':h(c),'verdict':'SUPPORTED_AS_RECORDED_CONSTRAINT'})
  for k in pk:claims.append({'claim_id':f"E14-{k['consequence_id']}",'possibility_id':pid,'kind':'CONSEQUENCE_PROOF','source_id':k['consequence_id'],'source_sha256':h(k),'verdict':'SUPPORTED_AS_LOGICAL_EFFECT_ONLY'})
  rows.append({'possibility_id':pid,'grade':grade,'grade_reasons':reasons,'constraint_ids':[c['constraint_id'] for c in pc],'consequence_ids':[k['consequence_id'] for k in pk],'limits':['NOT_FEASIBILITY','NOT_SAFETY','NOT_AUTHORITY','NOT_ACTION']})
 rows.sort(key=lambda x:x['possibility_id']);claims.sort(key=lambda x:x['claim_id'])
 return {'schema_version':'stage14-evidence-state-v1.1','stage_verdict':'DEMONSTRATED','possibility_grades':rows,'material_claims':claims,'claim_count':len(claims),'grade_counts':{g:sum(r['grade']==g for r in rows) for g in ['ESTABLISHED_CONTEXT_ONLY','UNDETERMINED']},'boundaries':['grades evaluate promoted proof records only','UNDETERMINED is worst-case for every candidate','no grade establishes a solution method']}
