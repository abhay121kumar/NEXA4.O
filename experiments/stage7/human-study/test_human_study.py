from __future__ import annotations
import copy, importlib.util, json, subprocess, sys, tempfile, unittest
from dataclasses import FrozenInstanceError
from pathlib import Path

HERE=Path(__file__).resolve().parent
SPEC=importlib.util.spec_from_file_location("human_study",HERE/"human_study.py"); hs=importlib.util.module_from_spec(SPEC); sys.modules[SPEC.name]=hs; SPEC.loader.exec_module(hs)
def read(name): return json.loads((HERE/"fixtures"/name).read_text(encoding="utf-8"))
def pairs(reduction=.8):
    return {"pairs":[{"participant_id":f"P{p:02d}","task_id":task,"baseline_seconds":100,"nexa_seconds":100*(1-reduction),"outputs_passed_required_gates":True,"disposition":"COMPLETE","reason_code":"COMPLETE"} for p in range(1,10) for task in hs.TASK_IDS]}

class HumanStudyTests(unittest.TestCase):
    def test_roster_has_exact_3_3_3_and_reserves(self):
        result=hs.validate_roster(read("synthetic-roster.json")); self.assertEqual((9,3,0),(result["primary_slots"],result["reserve_slots"],result["real_candidates"]))

    def test_roster_rejects_multiple_perspectives_role_and_exposure(self):
        for mutation in ("perspectives","project_roles","exposed"):
            candidate=read("synthetic-roster.json")
            if mutation=="perspectives": candidate["participants"][0][mutation]=["non_command_user","engineering_design"]
            elif mutation=="project_roles": candidate["participants"][0][mutation]=["truth_author"]
            else: candidate["participants"][0][mutation]=True
            with self.subTest(mutation=mutation), self.assertRaises(hs.ProtocolError): hs.validate_roster(candidate)

    def test_schedule_is_deterministic_exact_and_balanced(self):
        roster=read("synthetic-roster.json"); first=hs.generate_schedule("PUBLIC-SEED-C8-v0.1",roster); second=hs.generate_schedule("PUBLIC-SEED-C8-v0.1",roster)
        self.assertEqual(first,second); self.assertEqual(72,first["trial_count"]); self.assertEqual([4,5],sorted(first["condition_first_counts"].values()))
        for p in range(1,10):
            rows=[row for row in first["trials"] if row["participant_id"]==f"P{p:02d}"]
            self.assertEqual(8,len(rows)); self.assertEqual({("BASELINE",task) for task in hs.TASK_IDS}|{("NEXA",task) for task in hs.TASK_IDS},{(row["condition"],row["task_id"]) for row in rows})

    def test_event_ledger_is_immutable_and_replacement_pre_result_only(self):
        ledger=hs.EventLedger(); event=ledger.append(event_id="E1",participant_id="P01",event_type="WITHDRAWAL",at_utc="2026-01-01T00:00:00Z",reason_code="VOLUNTARY")
        with self.assertRaises(FrozenInstanceError): event.reason_code="changed"
        with self.assertRaisesRegex(hs.ProtocolError,"outcome-based"):
            ledger.activate_reserve(reserve_id="R-non_command_user",withdrawn_id="P01",reason_code="PRE_REGISTERED",outcome_unblinded=True,at_utc="2026-01-01T00:01:00Z")
        with self.assertRaisesRegex(hs.ProtocolError,"match the withdrawn"):
            ledger.activate_reserve(reserve_id="R-engineering_design",withdrawn_id="P01",reason_code="PRE_REGISTERED",outcome_unblinded=False,at_utc="2026-01-01T00:01:00Z")
        reserve=ledger.activate_reserve(reserve_id="R-non_command_user",withdrawn_id="P01",reason_code="PRE_REGISTERED",outcome_unblinded=False,at_utc="2026-01-01T00:01:00Z")
        self.assertEqual("RESERVE_ACTIVATED",reserve.event_type)

    def test_timing_formula_median_and_fast_wrong_ineligibility(self):
        result=hs.score_timings(pairs(.8)); self.assertEqual(36,result["eligible_pair_count"]); self.assertAlmostEqual(.8,result["median_reduction"]); self.assertTrue(result["pass"])
        candidate=pairs(.95); candidate["pairs"][0]["outputs_passed_required_gates"]=False
        result=hs.score_timings(candidate); self.assertEqual(35,result["eligible_pair_count"]); self.assertIsNone(result["median_reduction"]); self.assertFalse(result["pass"]); self.assertEqual(1,len(result["preserved_nonpassing"]))

    def test_failures_withdrawals_interventions_are_preserved(self):
        candidate=pairs(.8)
        for index,disposition in enumerate(("FAILED","WITHDRAWN","INTERVENTION")): candidate["pairs"][index]["disposition"]=disposition; candidate["pairs"][index]["reason_code"]=f"SYN-{disposition}"
        result=hs.score_timings(candidate); self.assertEqual(3,len(result["preserved_nonpassing"])); self.assertFalse(result["pass"])

    def test_facilitator_allows_only_script_and_no_effects(self):
        self.assertTrue(hs.validate_facilitator_events(read("facilitator-positive.json"))["valid"])
        mutations=({"free_text":"helpful hint"},{"coaching":True},{"task_replacement":True},{"production_effect":"PRODUCTION_RELEASE"},{"clarification_id":"FREEFORM"})
        for mutation in mutations:
            events=read("facilitator-positive.json"); events[1].update(mutation)
            with self.subTest(mutation=mutation), self.assertRaises(hs.ProtocolError): hs.validate_facilitator_events(events)

    def test_gates_are_honest_and_remain_not_ready(self):
        result=hs.validate_gates(read("public-gates.json")); self.assertEqual("NOT READY",result["status"]); self.assertFalse(result["c8_ready"])
        candidate=read("public-gates.json"); candidate["human_run_authorized"]=True
        with self.assertRaises(hs.ProtocolError): hs.validate_gates(candidate)

    def test_cli_is_deterministic_and_invalid_nonzero(self):
        cli=HERE/"human_study_cli.py"
        with tempfile.TemporaryDirectory() as temp:
            path=Path(temp)/"input.json"; path.write_text(json.dumps(read("synthetic-roster.json")),encoding="utf-8")
            a=subprocess.run([sys.executable,"-B",str(cli),"schedule",str(path),"--seed","PUBLIC-SEED-C8-v0.1"],capture_output=True,text=True); b=subprocess.run([sys.executable,"-B",str(cli),"schedule",str(path),"--seed","PUBLIC-SEED-C8-v0.1"],capture_output=True,text=True)
            self.assertEqual(0,a.returncode); self.assertEqual(a.stdout,b.stdout)
            path.write_text("{}",encoding="utf-8"); bad=subprocess.run([sys.executable,"-B",str(cli),"roster",str(path)],capture_output=True,text=True); self.assertEqual(3,bad.returncode)

if __name__=="__main__": unittest.main()
