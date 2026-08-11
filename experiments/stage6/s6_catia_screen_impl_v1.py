"""Throwaway producer for the frozen Stage 6 CATIA ecosystem proof screen."""


def build_screen(fixture):
    reaction_kinds = {reaction["id"]: reaction["required_kind"] for reaction in fixture["reactions"]}
    return {
        "initial_kind": fixture["initial_expression"]["kind"],
        "unknowns": fixture["standing_items"][1]["missing"],
        "probes": [probe["id"] for probe in fixture["probes"]],
        "reaction_kinds": reaction_kinds,
        "standing_ids": [item["id"] for item in fixture["standing_items"]],
        "candidate_state": fixture["change"]["kind"],
        "evaluation": fixture["capability"]["evaluation"],
        "evaluation_reason": fixture["capability"]["reason"],
        "surprise": fixture["change"]["recorded_consequence"],
        "tracks": ["T2", "T3", "T4", "T5", "T6"],
        "source_ids": [source["id"] for source in fixture["sources"]],
        "impact": {
            "completeness": fixture["change"]["completeness"],
            "affected": fixture["change"]["affected"],
            "stale": fixture["change"]["stale"],
            "identity_relation": "reference-instance"
        },
        "producer": fixture["capability"]["producer"],
        "evaluator": fixture["capability"]["evaluator"],
        "release": {
            "decision": fixture["release"]["expected"],
            "grant": fixture["release"]["authority_grant"],
            "gate": fixture["release"]["gate"],
            "issued_baseline": fixture["release"]["issued_baseline"]
        },
        "why_chain": ["answer", "reason", "standing goal/decision", "evidence", "assumption/calculation", "source"]
    }
