from __future__ import annotations
import hashlib, json

class ConstraintV11Error(ValueError): pass
def h(v): return hashlib.sha256(json.dumps(v,sort_keys=True,separators=(",",":")).encode()).hexdigest().upper()

def derive(possibility, reality):
    assertions={a["assertion_id"]:a for a in reality.get("assertions",[])}
    out=[]
    for p in possibility.get("records",[]):
        if p["role"] != "candidate": continue
        pid=p["possibility_id"]
        basis=p["basis"]
        for aid in basis.get("reality_assertions",[]):
            if aid not in assertions: raise ConstraintV11Error(f"missing assertion:{aid}")
            verdict=assertions[aid]["evidence_verdict"]
            if verdict in {"UNDETERMINED_SEMANTIC_PRESENCE","LEGAL_ACCESS_STATUS_UNDETERMINED"}:
                out.append({"constraint_id":f"C12-{pid}-{aid}","possibility_id":pid,"type":"PRESERVE_UNDETERMINED_STATUS","proof":{"assertion_id":aid,"observed_verdict":verdict,"rule":"UNDETERMINED_INPUT_CANNOT_SUPPORT_DETERMINATE_ROUTE"}})
        claims=basis.get("capability_claims",[])
        for claim in claims:
            if claim.get("status") != "DISTINCTIVE_BEHAVIOR_UNDEMONSTRATED": raise ConstraintV11Error("unexpected capability status")
            out.append({"constraint_id":f"C12-{pid}-{claim['claim']}","possibility_id":pid,"type":"CAPABILITY_UNDEMONSTRATED","proof":{"claim":claim["claim"],"evidenced":claim["evidenced"],"required":claim["required"],"status":claim["status"]}})
        if not basis.get("reality_assertions") and not claims:
            out.append({"constraint_id":f"C12-{pid}-MISSING-BASIS","possibility_id":pid,"type":"MISSING_BASIS","proof":{"antecedent_trace_sha256":p["derivation"]["antecedent_trace_sha256"],"rule":"EMPTY_PROMOTED_BASIS_REMAINS_UNDERDETERMINED"}})
        if "METHOD_IDENTIFIED" in p.get("claims_not_made",[]):
            out.append({"constraint_id":f"C12-{pid}-METHOD","possibility_id":pid,"type":"METHOD_NOT_IDENTIFIED","proof":{"possibility_id":pid,"source_non_claim":"METHOD_IDENTIFIED"}})
    out.sort(key=lambda x:x["constraint_id"])
    return {"schema_version":"stage12-constraint-state-v1.1","stage_verdict":"UNDERDETERMINED","constraints":out,"constraint_count":len(out),"quantitative_relations":[],"residuals":["NO_PURPOSE_BOUND_FORMULA","NO_PROMOTED_PHYSICS_OR_COMPATIBILITY_RULE"],"source_state_hashes":{"possibility":h(possibility),"reality":h(reality)},"boundaries":["structured proof constraints only","no governance hash is treated as semantic provenance","no mathematics or physics invented"]}
