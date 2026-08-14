from __future__ import annotations
import importlib.util,json,sqlite3,sys,tempfile,threading,unittest
from pathlib import Path
HERE=Path(__file__).resolve().parent
SPEC=importlib.util.spec_from_file_location("development_slice_v02",HERE/"development_slice_v02.py");v=importlib.util.module_from_spec(SPEC);sys.modules[SPEC.name]=v;SPEC.loader.exec_module(v)
class V02Tests(unittest.TestCase):
 def setUp(self):self.temp=tempfile.TemporaryDirectory();self.path=Path(self.temp.name)/"store.sqlite";self.store=v.SQLiteStore(self.path)
 def tearDown(self):self.temp.cleanup()
 def test_concurrent_stale_base_surfaces_conflict(self):
  base=self.store.seed_subject("SYN-SUBJECT","base");barrier=threading.Barrier(2);results=[]
  def worker(n):barrier.wait();results.append(self.store.propose(f"P{n}","SYN-SUBJECT",base,f"value-{n}"))
  threads=[threading.Thread(target=worker,args=(n,)) for n in (1,2)];[x.start() for x in threads];[x.join() for x in threads]
  self.assertEqual(["ACCEPTED","CONFLICT"],sorted(results));self.assertEqual("ok",self.store.integrity())
 def test_duplicate_64_concurrent_and_64_after_reopen(self):
  barrier=threading.Barrier(64);inserted=[]
  def worker():barrier.wait();inserted.append(self.store.deliver("IDEMP-1",{"value":"same"},"2026-01-01Z"))
  threads=[threading.Thread(target=worker) for _ in range(64)];[x.start() for x in threads];[x.join() for x in threads]
  reopened=v.SQLiteStore(self.path);inserted.extend(reopened.deliver("IDEMP-1",{"value":"same"},"2026-01-01Z") for _ in range(64))
  with reopened.connect() as c:count=c.execute("SELECT count(*) FROM events").fetchone()[0]
  self.assertEqual(1,sum(inserted));self.assertEqual(1,count)
 def test_idempotency_tamper_rejected(self):
  self.store.deliver("IDEMP-1",{"value":"same"},"2026-01-01Z")
  with self.assertRaisesRegex(v.V02Error,"payload conflict"):self.store.deliver("IDEMP-1",{"value":"different"},"2026-01-01Z")
 def test_history_exact_shape_and_index(self):
  [self.store.add_history("SYN",i,i,f"v{i}") for i in range(100)];r=self.store.reconstruct_100("SYN",[(i,i) for i in range(100)])
  self.assertEqual((100,100,1.0),(r["records_scanned"],r["reconstructions"],r["scan_ratio"]));self.assertTrue(any("INDEX" in row[-1].upper() for row in r["query_plan"]))
 def test_issued_regeneration_and_database_tamper_discriminator(self):
  body=self.store.issue("ISSUE-1","BASE-1",["I2","I1"],["R1"]);self.assertEqual(body,self.store.regenerate("ISSUE-1"))
  with self.store.connect() as c:c.execute("UPDATE issued SET baseline_id='TAMPER' WHERE issue_id='ISSUE-1'")
  self.assertNotEqual(body,self.store.regenerate("ISSUE-1"))
 def test_capability_hang_and_malformed_preserve_store(self):
  hang=v.run_capability(self.store,HERE/"fixtures"/"capability_hang.py",.25,10_000_000);bad=v.run_capability(self.store,HERE/"fixtures"/"capability_malformed.py",.25,10_000_000)
  self.assertEqual("TIMEOUT",hang.status);self.assertEqual("MALFORMED",bad.status);self.assertFalse(hang.memory_limit_enforced);self.assertEqual(("ok","ok"),(hang.store_integrity_after,bad.store_integrity_after))
if __name__=="__main__":unittest.main()
