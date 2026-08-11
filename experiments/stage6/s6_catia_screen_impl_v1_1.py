"""Throwaway producer for the frozen Stage 6 CATIA ecosystem proof screen v1.1."""


def build_screen(fixture):
    bindings = {}
    for track, source_ids in fixture["track_bindings"].items():
        bindings[track] = [
            {
                "source_id": source_id,
                "interpretation": fixture["sources"][source_id]["interpretation"],
                "record_time": fixture["source_record_time"]
            }
            for source_id in source_ids
        ]
    return {
        "initial_kind": fixture["initial_expression"]["kind"],
        "unknowns": list(fixture["unknowns"]),
        "probes": list(fixture["probes"]),
        "reaction_kinds": dict(fixture["reactions"]),
        "standing_ids": list(fixture["standing_ids"]),
        "response_order": ["understanding", "unknowns", "probes", "warning", "candidate"],
        "candidate_state": fixture["change"]["kind"],
        "evaluation": fixture["capability"]["evaluation"],
        "evaluation_reason": fixture["capability"]["reason"],
        "warning": fixture["change"]["warning"],
        "track_bindings": bindings,
        "impact": {
            "completeness": fixture["change"]["completeness"],
            "affected": list(fixture["change"]["affected"]),
            "stale": list(fixture["change"]["stale"]),
            "identity_relation": "reference-instance"
        },
        "producer": fixture["capability"]["producer"],
        "evaluator": fixture["capability"]["evaluator"],
        "release": dict(fixture["release"]),
        "why_chain": list(fixture["why_chain"])
    }
