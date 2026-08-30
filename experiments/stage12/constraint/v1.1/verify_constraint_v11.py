from __future__ import annotations
def expected(possibility,reality):
    assertions={a["assertion_id"]:a for a in reality["assertions"]}; out=[]
    for p in possibility["records"]:
        if p["role"]!="candidate": continue
        pid=p["possibility_id"]; basis=p["basis"]
        for aid in basis.get("reality_assertions",[]):
            verdict=assertions[aid]["evidence_verdict"]
            if verdict in {"UNDETERMINED_SEMANTIC_PRESENCE","LEGAL_ACCESS_STATUS_UNDETERMINED"}:
                out.append({"constraint_id":f"C12-{pid}-{aid}","possibility_id":pid,"type":"PRESERVE_UNDETERMINED_STATUS","proof":{"assertion_id":aid,"observed_verdict":verdict,"rule":"UNDETERMINED_INPUT_CANNOT_SUPPORT_DETERMINATE_ROUTE"}})
        claims=basis.get("capability_claims",[])
        for c in claims: out.append({"constraint_id":f"C12-{pid}-{c['claim']}","possibility_id":pid,"type":"CAPABILITY_UNDEMONSTRATED","proof":{"claim":c["claim"],"evidenced":c["evidenced"],"required":c["required"],"status":c["status"]}})
        if not basis.get("reality_assertions") and not claims: out.append({"constraint_id":f"C12-{pid}-MISSING-BASIS","possibility_id":pid,"type":"MISSING_BASIS","proof":{"antecedent_trace_sha256":p["derivation"]["antecedent_trace_sha256"],"rule":"EMPTY_PROMOTED_BASIS_REMAINS_UNDERDETERMINED"}})
        if "METHOD_IDENTIFIED" in p["claims_not_made"]: out.append({"constraint_id":f"C12-{pid}-METHOD","possibility_id":pid,"type":"METHOD_NOT_IDENTIFIED","proof":{"possibility_id":pid,"source_non_claim":"METHOD_IDENTIFIED"}})
    return sorted(out,key=lambda x:x["constraint_id"])
def verify(state,possibility,reality):
    failures=[]
    if state.get("constraints") != expected(possibility,reality): failures.append("constraints differ from independent derivation")
    if state.get("quantitative_relations") != []: failures.append("unproved quantitative relation")
    forbidden={"statement","formula","governance_document","provenance_verified"}
    for c in state.get("constraints",[]):
        if forbidden.intersection(c): failures.append(f"authored/unproved field:{c.get('constraint_id')}")
    if state.get("stage_verdict")!="UNDERDETERMINED": failures.append("verdict must remain UNDERDETERMINED")
    return failures
