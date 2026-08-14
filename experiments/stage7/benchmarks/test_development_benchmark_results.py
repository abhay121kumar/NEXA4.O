from __future__ import annotations
import copy, importlib.util, json, sys, unittest
from pathlib import Path
HERE=Path(__file__).resolve().parent
SPEC=importlib.util.spec_from_file_location("development_benchmark_runner",HERE/"development_benchmark_runner.py");runner=importlib.util.module_from_spec(SPEC);sys.modules[SPEC.name]=runner;SPEC.loader.exec_module(runner)
RUN=HERE/"runs"/"development-v0.1"/"run-manifest.json"
class BenchmarkResultTests(unittest.TestCase):
    def setUp(self): self.manifest=json.loads(RUN.read_text(encoding="utf-8"))
    def test_saved_run_is_valid_and_honest(self):
        runner.validate_manifest(self.manifest);self.assertEqual({"total":20,"run":2,"pass":2,"fail":0,"not_applicable":2,"blocked_not_run":16},self.manifest["summary"])
    def test_bound_identities_resolve(self):
        for relative,identity in self.manifest["identities"].items():
            path=runner.PROJECT/relative;self.assertEqual(path.stat().st_size,identity["bytes"]);self.assertEqual(runner.digest(path),identity["sha256"])
    def test_scale_substitution_and_missing_raw_evidence_rejected(self):
        candidate=copy.deepcopy(self.manifest);item=candidate["results"][0];item.update(state="RUN",verdict="PASS",workload_shape={"exact_frozen_shape":False},raw_observations={"value":1})
        with self.assertRaisesRegex(runner.BenchmarkError,"scale substitution"):runner.validate_manifest(candidate)
        candidate=copy.deepcopy(self.manifest);run=next(item for item in candidate["results"] if item["state"]=="RUN");run["raw_observations"]=None
        with self.assertRaisesRegex(runner.BenchmarkError,"missing raw evidence"):runner.validate_manifest(candidate)
    def test_post_result_na_rejected(self):
        candidate=copy.deepcopy(self.manifest);item=next(item for item in candidate["results"] if item["state"]=="NOT_APPLICABLE");item["verdict"]="PASS";item["raw_observations"]={"observed":1}
        with self.assertRaisesRegex(runner.BenchmarkError,"pre-result"):runner.validate_manifest(candidate)
if __name__=="__main__":unittest.main()
