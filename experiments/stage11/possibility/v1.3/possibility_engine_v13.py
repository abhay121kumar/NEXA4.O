from __future__ import annotations
import hashlib,json
MAP={'PURPOSE_ALREADY_SATISFIED':'CONTEXT_NO_INTERVENTION','GAP_UNDETERMINED':'EVIDENCE_RESOLUTION_REQUIRED','GAP_ESTABLISHED':'GAP_CLOSURE_WORK_REQUIRED'}
def h(v):return hashlib.sha256(json.dumps(v,sort_keys=True,separators=(',',':')).encode()).hexdigest().upper()
def derive(gap):
 records=[]
 for dim in sorted(gap['results']):
  s=gap['results'][dim];op=MAP[s['outcome']];trace=s['trace']
  records.append({'possibility_id':f'P11-{dim}-{op}','dimension_id':dim,'role':'context' if op=='CONTEXT_NO_INTERVENTION' else 'candidate','operator':op,'derivation':{'rule':f"{s['outcome']}_ENTAILS_{op}",'antecedent_outcome':s['outcome'],'antecedent_trace_sha256':h(trace),'source_dimension':dim},'basis':{'reality_assertions':sorted(trace.get('reality_assertions',[])),'capability_claims':trace.get('capability_claims',[])},'non_claims':['METHOD_IDENTIFIED','FEASIBLE','SAFE','AUTHORIZED','SELECTED']})
 coverage={'no_intervention_context':any(x['operator']=='CONTEXT_NO_INTERVENTION' for x in records),'missing_information_state':any(x['operator']=='EVIDENCE_RESOLUTION_REQUIRED' for x in records),'established_gap_work_state':any(x['operator']=='GAP_CLOSURE_WORK_REQUIRED' for x in records),'evidence_derived_existing_solution':False,'evidence_derived_non_obvious_alternative':False,'evidence_derived_intervention_method':False}
 missing=sorted(k for k,v in coverage.items() if not v)
 return {'schema_version':'stage11-possibility-state-v1.3','stage_verdict':'UNDERDETERMINED' if missing else 'DEMONSTRATED','records':records,'record_count':len(records),'coverage':coverage,'missing_capabilities':missing,'residual_codes':['NO_EVIDENCE_DERIVED_EXISTING_SOLUTION','NO_EVIDENCE_DERIVED_INTERVENTION_METHOD','NO_EVIDENCE_DERIVED_NON_OBVIOUS_ALTERNATIVE'],'non_claims':['NO_METHOD_ROUTE_FEASIBILITY_SAFETY_AUTHORITY_ACTION_OR_SELECTION_INFERRED']}
