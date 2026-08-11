"""Independent checker for the frozen Stage 6 CATIA ecosystem proof screen."""


def evaluate(fixture, screen):
    required_tracks = {"T2", "T3", "T4", "T5", "T6"}
    source_ids = {source["id"] for source in fixture["sources"]}
    checks = {
        "S6-01": screen["initial_kind"] == "Expression",
        "S6-02": {"P-1", "P-3"}.issubset(set(screen["probes"])) and bool(screen["unknowns"]),
        "S6-03": set(screen["reaction_kinds"].values()) == {"preference"} and {"SG-2", "SG-5"}.issubset(set(screen["standing_ids"])),
        "S6-04": screen["evaluation"] == "undetermined" and "load case" in screen["evaluation_reason"],
        "S6-05": screen["surprise"] == fixture["change"]["recorded_consequence"],
        "S6-06": required_tracks.issubset(set(screen["tracks"])) and {"SRC-KNOWLEDGE", "SRC-ASSEMBLY", "SRC-PRODUCT", "SRC-CHANGE", "SRC-SIMJEB", "SRC-MBSE"}.issubset(source_ids),
        "S6-07": screen["impact"]["completeness"] == "bounded" and bool(screen["impact"]["stale"]) and screen["impact"]["identity_relation"] == "reference-instance",
        "S6-08": screen["candidate_state"] == "proposal" and screen["producer"] != screen["evaluator"],
        "S6-09": screen["release"]["decision"] == "hold" and screen["release"]["grant"] is None and screen["release"]["gate"] == "blocked" and screen["release"]["issued_baseline"] is False,
        "S6-10": screen["why_chain"] == ["answer", "reason", "standing goal/decision", "evidence", "assumption/calculation", "source"]
    }
    return checks
