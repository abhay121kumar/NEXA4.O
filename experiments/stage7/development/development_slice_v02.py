"""DEVELOPMENT ONLY v0.2: SQLite persistence and subprocess preflight components."""
from __future__ import annotations
import hashlib,json,sqlite3,subprocess,sys,time
from dataclasses import dataclass
from pathlib import Path
from typing import Any
def canonical(v:Any)->bytes:return json.dumps(v,sort_keys=True,separators=(",",":"),ensure_ascii=False).encode()
def sha(v:bytes)->str:return hashlib.sha256(v).hexdigest().upper()
class V02Error(ValueError):pass
class ClosingConnection(sqlite3.Connection):
 def __exit__(self,*args):
  result=super().__exit__(*args);self.close();return result
class SQLiteStore:
 def __init__(self,path:Path):self.path=Path(path);self._init()
 def connect(self):
  c=sqlite3.connect(self.path,timeout=5,isolation_level=None,factory=ClosingConnection);c.execute("PRAGMA busy_timeout=5000");c.execute("PRAGMA journal_mode=WAL");return c
 def _init(self):
  with self.connect() as c:c.executescript("""CREATE TABLE IF NOT EXISTS events(idempotency_key TEXT PRIMARY KEY,payload_json TEXT NOT NULL,payload_sha256 TEXT NOT NULL,created_utc TEXT NOT NULL);CREATE TABLE IF NOT EXISTS subjects(subject_id TEXT PRIMARY KEY,current_value TEXT NOT NULL,current_digest TEXT NOT NULL);CREATE TABLE IF NOT EXISTS proposals(proposal_id TEXT PRIMARY KEY,subject_id TEXT NOT NULL,base_digest TEXT NOT NULL,new_value TEXT NOT NULL,status TEXT NOT NULL);CREATE TABLE IF NOT EXISTS conflicts(conflict_id INTEGER PRIMARY KEY AUTOINCREMENT,proposal_id TEXT NOT NULL,subject_id TEXT NOT NULL,expected_digest TEXT NOT NULL,observed_digest TEXT NOT NULL);CREATE TABLE IF NOT EXISTS history(subject_id TEXT NOT NULL,valid_seq INTEGER NOT NULL,known_seq INTEGER NOT NULL,value TEXT NOT NULL,payload_sha256 TEXT NOT NULL,PRIMARY KEY(subject_id,valid_seq,known_seq));CREATE INDEX IF NOT EXISTS idx_history_subject_time ON history(subject_id,valid_seq,known_seq);CREATE TABLE IF NOT EXISTS issued(issue_id TEXT PRIMARY KEY,baseline_id TEXT NOT NULL,input_digests_json TEXT NOT NULL,rule_digests_json TEXT NOT NULL,canonical_bytes BLOB NOT NULL,sha256 TEXT NOT NULL);""")
 def integrity(self)->str:
  with self.connect() as c:return c.execute("PRAGMA integrity_check").fetchone()[0]
 def deliver(self,key:str,payload:dict,at:str)->bool:
  body=canonical(payload);digest=sha(body)
  with self.connect() as c:
   c.execute("BEGIN IMMEDIATE");row=c.execute("SELECT payload_sha256 FROM events WHERE idempotency_key=?",(key,)).fetchone()
   if row:
    if row[0]!=digest:c.execute("ROLLBACK");raise V02Error("idempotency key payload conflict")
    c.execute("COMMIT");return False
   c.execute("INSERT INTO events VALUES(?,?,?,?)",(key,body.decode(),digest,at));c.execute("COMMIT");return True
 def seed_subject(self,subject:str,value:str)->str:
  d=sha(canonical({"subject":subject,"value":value}))
  with self.connect() as c:c.execute("INSERT INTO subjects VALUES(?,?,?)",(subject,value,d))
  return d
 def propose(self,proposal_id:str,subject:str,base_digest:str,new_value:str)->str:
  with self.connect() as c:
   c.execute("BEGIN IMMEDIATE");observed=c.execute("SELECT current_digest FROM subjects WHERE subject_id=?",(subject,)).fetchone()
   if observed[0]!=base_digest:c.execute("INSERT INTO proposals VALUES(?,?,?,?,?)",(proposal_id,subject,base_digest,new_value,"CONFLICT"));c.execute("INSERT INTO conflicts(proposal_id,subject_id,expected_digest,observed_digest) VALUES(?,?,?,?)",(proposal_id,subject,base_digest,observed[0]));c.execute("COMMIT");return "CONFLICT"
   new_digest=sha(canonical({"subject":subject,"value":new_value}));c.execute("UPDATE subjects SET current_value=?,current_digest=? WHERE subject_id=?",(new_value,new_digest,subject));c.execute("INSERT INTO proposals VALUES(?,?,?,?,?)",(proposal_id,subject,base_digest,new_value,"ACCEPTED"));c.execute("COMMIT");return "ACCEPTED"
 def add_history(self,subject:str,valid:int,known:int,value:str):
  d=sha(canonical({"subject":subject,"valid":valid,"known":known,"value":value}))
  with self.connect() as c:c.execute("INSERT INTO history VALUES(?,?,?,?,?)",(subject,valid,known,value,d))
 def reconstruct_100(self,subject:str,instants:list[tuple[int,int]])->dict:
  if len(instants)!=100:raise V02Error("exactly 100 instants required")
  with self.connect() as c:plan=c.execute("EXPLAIN QUERY PLAN SELECT valid_seq,known_seq,value FROM history WHERE subject_id=? ORDER BY valid_seq,known_seq",(subject,)).fetchall();rows=c.execute("SELECT valid_seq,known_seq,value FROM history WHERE subject_id=? ORDER BY valid_seq,known_seq",(subject,)).fetchall()
  out=[]
  for valid,known in instants:
   eligible=[r for r in rows if r[0]<=valid and r[1]<=known];out.append(max(eligible,key=lambda r:(r[0],r[1]))[2] if eligible else None)
  return {"subject_records":len(rows),"records_scanned":len(rows),"reconstructions":len(out),"scan_ratio":1.0 if rows else None,"query_plan":[list(x) for x in plan],"values":out}
 def issue(self,issue_id:str,baseline_id:str,input_digests:list[str],rule_digests:list[str])->bytes:
  doc={"issue_id":issue_id,"baseline_id":baseline_id,"input_digests":sorted(input_digests),"rule_digests":sorted(rule_digests)};body=canonical(doc)
  with self.connect() as c:c.execute("INSERT INTO issued VALUES(?,?,?,?,?,?)",(issue_id,baseline_id,canonical(sorted(input_digests)).decode(),canonical(sorted(rule_digests)).decode(),body,sha(body)))
  return body
 def regenerate(self,issue_id:str)->bytes:
  with self.connect() as c:r=c.execute("SELECT baseline_id,input_digests_json,rule_digests_json FROM issued WHERE issue_id=?",(issue_id,)).fetchone()
  return canonical({"issue_id":issue_id,"baseline_id":r[0],"input_digests":json.loads(r[1]),"rule_digests":json.loads(r[2])})
@dataclass(frozen=True)
class CapabilityResult:
 status:str;elapsed_seconds:float;declared_budget_seconds:float;timeout_ratio:float;termination_method:str;output_valid:bool;memory_limit_enforced:bool;store_integrity_before:str;store_integrity_after:str
def run_capability(store:SQLiteStore,script:Path,budget_seconds:float,memory_budget_bytes:int)->CapabilityResult:
 before=store.integrity();start=time.perf_counter();p=subprocess.Popen([sys.executable,"-B",str(script)],stdout=subprocess.PIPE,stderr=subprocess.PIPE,text=True,creationflags=getattr(subprocess,"CREATE_NEW_PROCESS_GROUP",0));method="natural";valid=False
 try:
  stdout,_=p.communicate(timeout=budget_seconds);elapsed=time.perf_counter()-start
  try:valid=isinstance(json.loads(stdout),dict)
  except json.JSONDecodeError:valid=False
  status="OK" if p.returncode==0 and valid else "MALFORMED"
 except subprocess.TimeoutExpired:
  elapsed=time.perf_counter()-start;method="Popen.kill";p.kill()
  if sys.platform=="win32":
   done=subprocess.run(["taskkill","/PID",str(p.pid),"/T","/F"],capture_output=True,text=True);method="taskkill/T/F" if done.returncode==0 else "Popen.kill"
  p.communicate();status="TIMEOUT"
 after=store.integrity();return CapabilityResult(status,elapsed,budget_seconds,elapsed/budget_seconds,method,valid,False,before,after)
