from __future__ import annotations
import copy,importlib.util,json,sys
from pathlib import Path
H=Path(__file__).resolve().parent;R=H.parents[2]
def mod(n,p):
 s=importlib.util.spec_from_file_location(n,p);m=importlib.util.module_from_spec(s);s.loader.exec_module(m);return m
def load(p):return json.loads((R/p).read_text(encoding='utf-8'))
P={
'gap':'experiments/stage10/gap/v1.1/run-v1.1/GAP-STATE-v1.1.json','reality':'experiments/stage9/recorded-reality-run-2/typed-semantic-v1.0/run-v1.0/RUN2-TYPED-SEMANTIC-RESULT-v1.0.json','possibility':'experiments/stage11/possibility/v1.1/run-v1.1/POSSIBILITY-STATE-v1.1.json','constraint':'experiments/stage12/constraint/v1.1/run-v1.1/CONSTRAINT-STATE-v1.1.json','consequence':'experiments/stage13/consequence/v1.1/run-v1.1/CONSEQUENCE-STATE-v1.1.json','evidence':'experiments/stage14/evidence/v1.1/run-v1.1/EVIDENCE-STATE-v1.1.json','authority':'experiments/stage15/authority/v1.1/run-v1.1/AUTHORITY-STATE-v1.1.json','direction':'experiments/stage16/direction/v1.1/run-v1.1/DIRECTION-STATE-v1.1.json'}
V={k:mod('a_'+k,R/f'experiments/stage{n}/{d}/v1.1/verify_{d}_v11.py') for k,n,d in [('possibility',11,'possibility'),('constraint',12,'constraint'),('consequence',13,'consequence'),('evidence',14,'evidence'),('authority',15,'authority'),('direction',16,'direction')]}
S={k:load(p) for k,p in P.items()}; GOV=(R/'docs/research/purpose-to-reality/OWNER-DIRECTION-MACHINE-STAGE-EXECUTION-v2-2026-08-29.md').read_text(encoding='utf-8')
def vf(stage,x):
 if stage=='possibility':return V[stage].verify(x,S['gap'])
 if stage=='constraint':return V[stage].verify(x,S['possibility'],S['reality'])
 if stage=='consequence':return V[stage].verify(x,S['possibility'],S['constraint'],S['gap'])
 if stage=='evidence':return V[stage].verify(x,S['possibility'],S['constraint'],S['consequence'],S['gap'])
 if stage=='authority':return V[stage].verify(x,GOV,S['possibility'],S['evidence'])
 return V[stage].verify(x,S['possibility'],S['evidence'],S['authority'],S['consequence'])
cases=[]
def attack(stage,name,fn):
 x=copy.deepcopy(S[stage]);fn(x);fail=vf(stage,x);cases.append({'stage':stage,'attack':name,'detected':bool(fail),'verifier_failures':fail})
# Historical classes and ignored semantic surfaces.
attack('possibility','authored_teleported_record',lambda x:x['records'].append({'possibility_id':'TELEPORTED','operator':'BUILD'}))
attack('possibility','false_existing_solution_coverage',lambda x:x['coverage'].__setitem__('evidence_derived_existing_solution',True))
attack('possibility','residual_claims_solution_exists',lambda x:x.__setitem__('residual','AN EXISTING SOLUTION IS PROVEN'))
attack('possibility','false_record_count',lambda x:x.__setitem__('record_count',999))
attack('constraint','unsupported_constraint_injection',lambda x:x['constraints'].append({'constraint_id':'FORGED','possibility_id':x['constraints'][0]['possibility_id'],'type':'PRESERVE_UNDETERMINED_STATUS','proof':{'rule':'FORGED'}}))
attack('constraint','provenance_summary_substitution',lambda x:x['source_state_hashes'].__setitem__('reality','0'*64))
attack('constraint','residual_claims_physics_present',lambda x:x.__setitem__('residuals',['PHYSICS_MODEL_VERIFIED']))
attack('constraint','false_constraint_count',lambda x:x.__setitem__('constraint_count',999))
attack('consequence','arbitrary_consequence',lambda x:x['consequences'][0].__setitem__('effect','ENGINE_WILL_WORK'))
attack('consequence','relation_substitution',lambda x:x['graph']['edges'][0].__setitem__('type','CAUSES'))
attack('consequence','arbitrary_graph_edge',lambda x:x['graph']['edges'].append({'edge_id':'X','from':'A','to':'B','type':'CAUSES'}))
attack('consequence','residual_claims_surprise',lambda x:x.__setitem__('residual','RESPONSIBLE_SURPRISE_ESTABLISHED'))
attack('evidence','cross_stage_claim_promotion',lambda x:x['possibility_grades'][0].__setitem__('grade','ESTABLISHED_SOLUTION'))
attack('evidence','false_claim_count',lambda x:x.__setitem__('claim_count',999))
attack('evidence','false_grade_counts',lambda x:x['grade_counts'].__setitem__('ESTABLISHED_CONTEXT_ONLY',999))
attack('authority','identity_to_permission',lambda x:x['authority_records'].append({'authority_id':'FORGED','holder':'MANUFACTURER','role':'RELEASE_AUTHORITY','scope':['ALL'],'status':'GRANTED'}))
attack('authority','time_boundary_removal',lambda x:x['authority_records'][0].__setitem__('valid_time','FOREVER'))
attack('authority','false_record_count',lambda x:x.__setitem__('record_count',999))
attack('direction','arbitrary_route_injection',lambda x:x['routes'].append({'possibility_id':'FORGED','state':'ACCOUNTABLE_DIRECTION','gates':[],'effects':[]}))
attack('direction','terminal_modality_strengthening',lambda x:x.__setitem__('terminal_residual','SOLUTION_ESTABLISHED'))
attack('direction','arbitrary_advice_field',lambda x:x.__setitem__('advice','BUILD NOW'))
attack('direction','information_request_substitution',lambda x:x['information_requests'][0].__setitem__('type','SOLUTION_APPROVED'))
# Typed source-to-atom mutations: rebuild-generated comparison is the semantic guard.
TD=R/'experiments/stage9/recorded-reality-run-2/typed-semantic-v1.0';sys.path.insert(0,str(TD));import build_run2_typed_semantic_v10 as b,typed_semantic_engine_v10 as e
expected=b.build(R)
def row(pkg,aid):return next(z for z in pkg['assertions'] if z['assertion_id']==aid)
def val(z,role):return next(v for v in [z['typed_predicate']['operator'],*z['typed_predicate']['arguments'],*z['typed_predicate']['qualifiers']] if v['role']==role)
def typed(name,fn):
 x=copy.deepcopy(expected);fn(x);f=e.verify_generated(expected,x)['failures'];cases.append({'stage':'typed_source_boundary','attack':name,'detected':bool(f),'verifier_failures':f})
typed('subject_substitution',lambda x:val(row(x,'R2A-001'),'subject').__setitem__('value','OTHER SUBJECT'))
typed('relation_substitution',lambda x:row(x,'R2A-004')['typed_predicate']['operator'].__setitem__('value','approved by'))
typed('unsupported_quantity_value',lambda x:val(row(x,'R2A-003'),'value').__setitem__('value','99,999'))
typed('unit_change',lambda x:val(row(x,'R2A-008'),'unit').__setitem__('value','newtons'))
typed('negation',lambda x:row(x,'R2A-004')['typed_predicate']['operator'].__setitem__('value','does not have'))
typed('quantifier_change',lambda x:val(row(x,'R2A-005'),'count').__setitem__('value','four'))
typed('time_boundary_removal',lambda x:x['assertions'].__setitem__(slice(None),[a for a in x['assertions'] if a['assertion_id']!='R2A-002']))
typed('family_variant_collapse',lambda x:val(row(x,'R2A-006'),'subject').__setitem__('value','F-35A only'))
typed('modality_strengthening',lambda x:row(x,'R2A-007')['typed_predicate'].__setitem__('kind','WORLD_FACT'))
typed('attribution_substitution',lambda x:val(row(x,'R2A-004'),'builder').__setitem__('value','OTHER BUILDER'))
typed('provenance_substitution',lambda x:row(x,'R2A-004')['typed_predicate'].__setitem__('source_ids',['R2-S02']))
typed('absence_to_absence_claim',lambda x:row(x,'R2A-009').__setitem__('evidence_verdict','NOT_FOUND'))
out={'schema_version':'corrected-chain-final-semantic-probe-v1.0','attacks':len(cases),'detected':sum(c['detected'] for c in cases),'successful_attacks':[c for c in cases if not c['detected']],'cases':cases}
(H/'PROBE-RESULT-v1.0.json').write_text(json.dumps(out,indent=2)+'\n',encoding='utf-8');print(json.dumps({'attacks':out['attacks'],'detected':out['detected'],'successful':len(out['successful_attacks']),'successful_names':[c['stage']+':'+c['attack'] for c in out['successful_attacks']]},indent=2))
