from __future__ import annotations
import hashlib,json,unittest
from pathlib import Path
HERE=Path(__file__).resolve().parent;PROJECT=HERE.parents[2];RUN=HERE/"runs"/"development-v0.2"/"run-manifest.json"
class V02RunTests(unittest.TestCase):
 def setUp(self):self.m=json.loads(RUN.read_text(encoding="utf-8"));self.by={x["question_id"]:x for x in self.m["results"]}
 def test_summary_and_exact_transitions(self):
  self.assertEqual({"total":20,"run":5,"pass":5,"fail":0,"not_applicable":2,"blocked_not_run":13},self.m["summary"])
  for q in ("Q-CONFLICT-BEHAVIOR","Q-HISTORY-COST","Q-ISSUED-REPRODUCIBILITY"):
   self.assertEqual(("RUN","PASS",True),(self.by[q]["state"],self.by[q]["verdict"],self.by[q]["exact_frozen_shape"]))
 def test_bound_identities_resolve(self):
  for rel,identity in self.m["identities"].items():
   path=PROJECT/rel;self.assertTrue(path.is_file(),rel);self.assertEqual(path.stat().st_size,identity["bytes"]);self.assertEqual(hashlib.sha256(path.read_bytes()).hexdigest().upper(),identity["sha256"])
 def test_duplicate_and_capability_remain_blocked_despite_preflight(self):
  self.assertEqual("BLOCKED_NOT_RUN",self.by["Q-DUPLICATE-DELIVERY"]["state"]);self.assertFalse(self.m["component_preflights"]["Q-DUPLICATE-DELIVERY"]["real_partition_semantics"])
  self.assertEqual("BLOCKED_NOT_RUN",self.by["Q-CAPABILITY-ISOLATION"]["state"]);self.assertFalse(self.m["component_preflights"]["Q-CAPABILITY-ISOLATION"]["hard_memory_limit_enforced"])
 def test_raw_phase1_metrics(self):
  c=self.by["Q-CONFLICT-BEHAVIOR"]["raw_observations"];self.assertEqual((2,1,1,0),(c["attempts"],c["accepted"],c["conflicts_surfaced"],c["silent_merges"]))
  h=self.by["Q-HISTORY-COST"]["raw_observations"];self.assertEqual((100,100,1.0),(h["subject_records"],h["reconstructions"],h["scan_ratio"]))
  i=self.by["Q-ISSUED-REPRODUCIBILITY"]["raw_observations"];self.assertEqual((1000,1000,0,1.0),(i["issued_records"],i["byte_identical"],i["mismatches"],i["byte_identical_rate"]))
 def test_run_versions_bind_distinct_result_documents_and_neither_claims_c6_pass(self):
  v1run=HERE/"runs"/"development-v0.1"/"run-manifest.json";v2run=RUN
  v1doc=PROJECT/"docs"/"strategy"/"STAGE-7-C6-DEVELOPMENT-BENCHMARK-RESULT-v0.1.md";v2doc=PROJECT/"docs"/"strategy"/"STAGE-7-C6-DEVELOPMENT-BENCHMARK-RESULT-v0.2.md"
  self.assertTrue(v1run.is_file());self.assertTrue(v2run.is_file());self.assertTrue(v1doc.is_file());self.assertTrue(v2doc.is_file())
  one=v1doc.read_text(encoding="utf-8");two=v2doc.read_text(encoding="utf-8")
  self.assertIn("runs/development-v0.1/run-manifest.json",one);self.assertNotIn("runs/development-v0.2/run-manifest.json",one)
  self.assertIn("runs/development-v0.2/run-manifest.json",two)
  self.assertIn("C6 NOT PASSED",one);self.assertIn("C6 NOT PASSED",two)
  self.assertNotIn("C6 PASS",one.replace("C6 NOT PASSED",""));self.assertNotIn("C6 PASS",two.replace("C6 NOT PASSED",""))
if __name__=="__main__":unittest.main()
