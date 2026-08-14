from __future__ import annotations
import copy,importlib.util,json,subprocess,sys,unittest
from pathlib import Path
HERE=Path(__file__).resolve().parent
PROJECT=HERE.parents[3]
SPEC=importlib.util.spec_from_file_location("c9_preflight",HERE/"c9_preflight.py");c9=importlib.util.module_from_spec(SPEC);sys.modules[SPEC.name]=c9;SPEC.loader.exec_module(c9)
FIX=HERE/"fixtures"/"current-fail-closed.json"
class C9Tests(unittest.TestCase):
    def test_current_state_fails_closed_with_exact_blockers(self):
        report=c9.validate(json.loads(FIX.read_text(encoding="utf-8")));self.assertFalse(report["ready"]);self.assertFalse(report["seal_created"])
        expected={"GATE_NOT_PASSED:C4","GATE_NOT_PASSED:C6","GATE_NOT_PASSED:C8","EXTERNAL_CUSTODY_POINTER_UNRESOLVED","CUSTODY_RECEIPTS_UNRESOLVED","CUSTODY_DIGEST_INVALID","EVALUATED_BUILD_IDENTITY_MISSING","MISSING_ARTIFACT:reviewer_record","MISSING_ARTIFACT:participant_enrolment","MISSING_ARTIFACT:recruitment_authorization","MISSING_ARTIFACT:human_run_authorization","MISSING_GATE_SIGNOFF:C4","MISSING_GATE_SIGNOFF:C6","MISSING_GATE_SIGNOFF:C8"}
        self.assertEqual(expected,set(report["blocker_codes"]))
        self.assertNotIn("GATE_NOT_PASSED:C5", report["blocker_codes"])
        self.assertNotIn("GATE_NOT_PASSED:C7", report["blocker_codes"])
    def test_missing_gate_and_declaration_are_detected(self):
        payload=json.loads(FIX.read_text(encoding="utf-8"));payload["gates"].pop("C2");payload["no_prior_evaluation"]={}
        blockers=set(c9.validate(payload)["blocker_codes"]);self.assertIn("MISSING_GATE_RECORD:C2",blockers);self.assertIn("NO_PRIOR_EVALUATION_DECLARATION_MISSING",blockers)
    def test_every_gate_artifact_resolves_and_c3_c5_are_distinct(self):
        payload=json.loads(FIX.read_text(encoding="utf-8"));artifacts={gate:item["artifact"] for gate,item in payload["gates"].items()}
        for gate,relative in artifacts.items():
            with self.subTest(gate=gate):self.assertTrue((PROJECT/relative).is_file(),relative)
        self.assertNotEqual(artifacts["C3"],artifacts["C5"])
        self.assertEqual("docs/strategy/STAGE-7-IR-01-C3-QUARANTINE-C4-CALIBRATION-RESEAL.md",artifacts["C3"])
    def test_skeleton_refuses_seal_request(self):
        payload=json.loads(FIX.read_text(encoding="utf-8"));payload["seal_requested"]=True
        with self.assertRaisesRegex(c9.PreflightError,"must not request"):c9.validate(payload)
    def test_c9_requires_reconciled_current_benchmark_registry(self):
        import hashlib
        payload=json.loads(FIX.read_text(encoding="utf-8"));binding=payload["benchmark_reconciliation"]
        path=PROJECT/binding["registry_artifact"]
        self.assertTrue(path.is_file())
        self.assertEqual(binding["registry_sha256"],hashlib.sha256(path.read_bytes()).hexdigest().upper())
        payload.pop("benchmark_reconciliation")
        self.assertIn("C6_BENCHMARK_RECONCILIATION_MISSING",c9.validate(payload)["blocker_codes"])
    def test_cli_returns_nonzero_fail_closed(self):
        result=subprocess.run([sys.executable,"-B",str(HERE/"c9_cli.py"),str(FIX)],capture_output=True,text=True);self.assertEqual(2,result.returncode);self.assertEqual("FAIL_CLOSED",json.loads(result.stdout)["status"])
if __name__=="__main__":unittest.main()
