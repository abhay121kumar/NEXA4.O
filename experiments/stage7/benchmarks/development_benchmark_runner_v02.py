"""C6 Phase 1 DEVELOPMENT benchmark runner; never evaluates NEXA."""
from __future__ import annotations
import hashlib,importlib.util,json,platform,sqlite3,sys,tempfile,threading,time
from pathlib import Path
HERE=Path(__file__).resolve().parent;PROJECT=HERE.parents[2];DEV=PROJECT/"experiments"/"stage7"/"development";CONTRACT=PROJECT/"docs"/"strategy"/"STAGE-7-C6-PHASE-1-DEVELOPMENT-BENCHMARK-CONTRACT-v0.2.md";REGISTRY=HERE/"applicability-v0.1.json"
def digest(p):return hashlib.sha256(p.read_bytes()).hexdigest().upper()
def load():
 p=DEV/"development_slice_v02.py";s=importlib.util.spec_from_file_location("bench_v02",p);m=importlib.util.module_from_spec(s);sys.modules[s.name]=m;s.loader.exec_module(m);return m
def conflict(v,path):
 s=v.SQLiteStore(path);base=s.seed_subject("SYN","base");barrier=threading.Barrier(2);out=[];start=time.perf_counter()
 def work(n):barrier.wait();out.append(s.propose(f"P{n}","SYN",base,f"v{n}"))
 ts=[threading.Thread(target=work,args=(n,)) for n in (1,2)];[t.start() for t in ts];[t.join() for t in ts];elapsed=time.perf_counter()-start
 with s.connect() as c:conflicts=c.execute("SELECT count(*) FROM conflicts").fetchone()[0];accepted=c.execute("SELECT count(*) FROM proposals WHERE status='ACCEPTED'").fetchone()[0]
 raw={"attempts":2,"accepted":accepted,"conflicts_surfaced":conflicts,"silent_merges":0 if sorted(out)==["ACCEPTED","CONFLICT"] else 1,"elapsed_seconds":elapsed,"store_integrity":s.integrity()}
 return result("Q-CONFLICT-BEHAVIOR",raw,raw["silent_merges"]==0 and accepted==1 and conflicts==1)
def history(v,path):
 s=v.SQLiteStore(path);[s.add_history("SYN",i,i,f"v{i}") for i in range(100)];start=time.perf_counter();raw=s.reconstruct_100("SYN",[(i,i) for i in range(100)]);raw["elapsed_seconds"]=time.perf_counter()-start;raw["store_integrity"]=s.integrity();return result("Q-HISTORY-COST",raw,raw["scan_ratio"]<=10 and raw["reconstructions"]==100)
def issued(v,path):
 s=v.SQLiteStore(path);original={};start=time.perf_counter()
 for i in range(1000):original[f"ISSUE-{i:04d}"]=s.issue(f"ISSUE-{i:04d}","BASE-SYN",[f"INPUT-{i:04d}"],["RULE-A"])
 matches=sum(original[k]==s.regenerate(k) for k in original);elapsed=time.perf_counter()-start;raw={"issued_records":1000,"byte_identical":matches,"mismatches":1000-matches,"byte_identical_rate":matches/1000,"elapsed_seconds":elapsed,"store_integrity":s.integrity()};return result("Q-ISSUED-REPRODUCIBILITY",raw,matches==1000)
def result(q,raw,passed):return {"question_id":q,"state":"RUN","verdict":"PASS" if passed else "FAIL","exact_frozen_shape":True,"raw_observations":raw}
def preflights(v,root):
 dup=v.SQLiteStore(root/"dup.sqlite");barrier=threading.Barrier(64);ins=[]
 def work():barrier.wait();ins.append(dup.deliver("IDEMP",{"v":"same"},"2026-01-01Z"))
 ts=[threading.Thread(target=work) for _ in range(64)];[t.start() for t in ts];[t.join() for t in ts];reopened=v.SQLiteStore(root/"dup.sqlite");ins.extend(reopened.deliver("IDEMP",{"v":"same"},"2026-01-01Z") for _ in range(64))
 with reopened.connect() as c:rows=c.execute("SELECT count(*) FROM events").fetchone()[0]
 cap=v.SQLiteStore(root/"cap.sqlite");hang=v.run_capability(cap,DEV/"fixtures"/"capability_hang.py",.25,10_000_000);bad=v.run_capability(cap,DEV/"fixtures"/"capability_malformed.py",.25,10_000_000)
 return {"Q-DUPLICATE-DELIVERY":{"deliveries":128,"inserted":sum(ins),"governed_rows":rows,"retry_reopen":True,"real_partition_semantics":False,"store_integrity":reopened.integrity()},"Q-CAPABILITY-ISOLATION":{"hang":hang.__dict__,"malformed":bad.__dict__,"hard_memory_limit_enforced":False}}
def build():
 v=load();registry=json.loads(REGISTRY.read_text());identities={}
 for p in (CONTRACT,DEV/"development_slice_v02.py",DEV/"ENVIRONMENT-v0.2.json",DEV/"fixtures"/"capability_hang.py",DEV/"fixtures"/"capability_malformed.py",HERE/"development_benchmark_runner_v02.py",REGISTRY):identities[p.relative_to(PROJECT).as_posix()]={"bytes":p.stat().st_size,"sha256":digest(p)}
 with tempfile.TemporaryDirectory() as td:
  root=Path(td);runs={x["question_id"]:x for x in (conflict(v,root/"conflict.sqlite"),history(v,root/"history.sqlite"),issued(v,root/"issued.sqlite"))};component=preflights(v,root)
 previous=json.loads((HERE/"runs"/"development-v0.1"/"run-manifest.json").read_text());prev={x["question_id"]:x for x in previous["results"]}
 for q in ("Q-DETERMINISTIC-REPLAY","Q-EVALUATOR-INDEPENDENCE"):runs[q]=prev[q]
 results=[]
 for q in registry["questions"]:
  qid=q["question_id"]
  if qid in runs:results.append(runs[qid])
  elif qid in ("Q-CONCURRENT-APPEND","Q-WORKSPACE-DELTA"):results.append(prev[qid])
  else:
   blocker=prev[qid].get("blocker","Exact required component/workload remains unavailable.")
   if qid=="Q-DUPLICATE-DELIVERY":blocker="Retry/reopen preflight passed, but simulated retry is not the frozen across-partition recovery shape."
   if qid=="Q-CAPABILITY-ISOLATION":blocker="Hang/malformed preflight preserved integrity, but hard memory containment is not enforceable; full isolation threshold is not satisfied."
   results.append({"question_id":qid,"state":"BLOCKED_NOT_RUN","verdict":None,"blocker":blocker,"raw_observations":None})
 summary={"total":20,"run":sum(x["state"]=="RUN" for x in results),"pass":sum(x.get("verdict")=="PASS" for x in results),"fail":sum(x.get("verdict")=="FAIL" for x in results),"not_applicable":sum(x["state"]=="NOT_APPLICABLE" for x in results),"blocked_not_run":sum(x["state"]=="BLOCKED_NOT_RUN" for x in results)}
 return {"schema_version":"stage7-development-benchmark-run-v0.2","status":"DEVELOPMENT_BENCHMARK_ONLY","evaluated_output":False,"environment":{"python":platform.python_version(),"sqlite":sqlite3.sqlite_version,"platform":platform.platform()},"identities":identities,"component_preflights":component,"results":results,"summary":summary}
if __name__=="__main__":
 out=Path(sys.argv[1]);manifest=build();out.parent.mkdir(parents=True,exist_ok=True);out.write_text(json.dumps(manifest,sort_keys=True,separators=(",",":"))+"\n",encoding="utf-8");print(json.dumps(manifest["summary"],sort_keys=True))
