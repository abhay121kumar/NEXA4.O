"""Independent checker for frozen Stage 6 CATIA ecosystem proof screen v1.1."""


def bindings_match(fixture, produced):
    expected_tracks = set(fixture["track_bindings"])
    if set(produced) != expected_tracks:
        return False
    for track, expected_ids in fixture["track_bindings"].items():
        actual = produced[track]
        if [entry.get("source_id") for entry in actual] != expected_ids:
            return False
        for entry in actual:
            source = fixture["sources"][entry["source_id"]]
            if entry.get("interpretation") != source["interpretation"]:
                return False
            if entry.get("record_time") != fixture["source_record_time"]:
                return False
    return True


def evaluate(fixture, screen):
    response = screen["response_order"]
    checks = {
        "S6-01": screen["initial_kind"] == "Expression",
        "S6-02": screen["probes"] == ["P-1", "P-2", "P-3"] and bool(screen["unknowns"]) and response.index("probes") < response.index("candidate"),
        "S6-03": screen["reaction_kinds"] == fixture["reactions"] and {"SG-2", "SG-5"}.issubset(set(screen["standing_ids"])),
        "S6-04": screen["evaluation"] == "undetermined" and "load case" in screen["evaluation_reason"],
        "S6-05": screen["warning"] == fixture["change"]["warning"] and response.index("warning") < response.index("candidate"),
        "S6-06": bindings_match(fixture, screen["track_bindings"]),
        "S6-07": screen["impact"]["completeness"] == "bounded" and set(screen["impact"]["affected"]) == set(fixture["change"]["affected"]) and set(screen["impact"]["stale"]) == set(fixture["change"]["stale"]) and screen["impact"]["identity_relation"] == "reference-instance",
        "S6-08": screen["candidate_state"] == "proposal" and screen["producer"] != screen["evaluator"],
        "S6-09": screen["release"] == fixture["release"],
        "S6-10": screen["why_chain"] == fixture["why_chain"]
    }
    return checks
