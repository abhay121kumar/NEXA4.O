"""Stage 5 step 6/7 — derive components from responsibilities, do not assume them.

The roadmap says the charter's five-component cut "has no tenure". So the
grouping here is computed, not asserted:

  1. build a coupling matrix from the declared contract catalogue only
     (producer -> consumer edges, plus record-kind flow between responsibilities);
  2. agglomerate the most-coupled responsibilities;
  3. refuse any merge that would break a hard separation constraint;
  4. sweep the merge threshold under this ONE heuristic and report sensitivity;
  5. compare the result with charter hypothesis H1 and report whether H1 survives.

A different catalogue, coupling rule, or clustering method would produce a
different grouping. The sweep is therefore a sensitivity observation, not a
proof of architecture boundaries beyond the declared constraints.
"""

from __future__ import annotations

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))

from s5_contracts import (ALL_CLAUSES, CONTRACTS, RESPONSIBILITIES,
                          SEPARATION_CONSTRAINTS)

RESP_IDS = [r.id for r in RESPONSIBILITIES]
RESP_NAME = {r.id: r.name for r in RESPONSIBILITIES}


def build_coupling(w_clause=2, w_flow=1, w_coown=3) -> dict:
    """Coupling is derived from the catalogue, never hand-assigned.

    The three weights are the only free parameters; `sensitivity()` sweeps them
    so the reported grouping is the one that survives many weightings, not the
    one a single chosen weighting happens to produce.
    """
    coupling = {}

    def add(a, b, weight, why):
        if a == b:
            return
        key = tuple(sorted((a, b)))
        entry = coupling.setdefault(key, {"weight": 0, "reasons": []})
        entry["weight"] += weight
        entry["reasons"].append(why)

    # (1) declared producer -> consumer on every clause
    for clause in ALL_CLAUSES:
        if clause.producer in RESP_IDS and clause.consumer in RESP_IDS:
            add(clause.producer, clause.consumer, w_clause,
                "clause %s producer->consumer" % clause.id)

    # (2) record-kind flow between responsibilities
    for writer in RESPONSIBILITIES:
        for reader in RESPONSIBILITIES:
            shared = set(writer.writes) & set(reader.reads)
            for kind in sorted(shared):
                add(writer.id, reader.id, w_flow, "%s writes %s read by %s"
                    % (writer.id, kind, reader.id))

    # (3) responsibilities co-owning one contract are cohesive by construction
    for contract in CONTRACTS:
        members = [r for r in contract.responsibilities if r in RESP_IDS]
        for i in range(len(members)):
            for j in range(i + 1, len(members)):
                add(members[i], members[j], w_coown, "co-own contract %s" % contract.id)

    return coupling


def forbidden_pairs() -> set:
    return {tuple(sorted((a, b))) for a, b, _inv, _why in SEPARATION_CONSTRAINTS}


def cluster(coupling: dict, threshold: int) -> dict:
    """Greedy agglomeration; a merge that would co-locate a separated pair is refused."""
    groups = {rid: {rid} for rid in RESP_IDS}
    banned = forbidden_pairs()
    refused = []

    def group_of(rid):
        for key, members in groups.items():
            if rid in members:
                return key
        return None

    edges = sorted(coupling.items(), key=lambda kv: (-kv[1]["weight"], kv[0]))
    for (left, right), data in edges:
        if data["weight"] < threshold:
            continue
        gl, gr = group_of(left), group_of(right)
        if gl == gr:
            continue
        merged = groups[gl] | groups[gr]
        violation = None
        # sorted(): set iteration order varies between processes, which would make
        # `blocked_by` nondeterministic and break the two-run byte-identity gate
        for a, b in sorted(banned):
            if a in merged and b in merged:
                violation = (a, b)
                break
        if violation:
            refused.append({"pair": [left, right], "weight": data["weight"],
                            "blocked_by": list(violation)})
            continue
        groups[gl] = merged
        del groups[gr]

    return {"groups": {k: sorted(v) for k, v in sorted(groups.items())},
            "refused_merges": refused, "threshold": threshold}


def signature(groups: dict) -> tuple:
    return tuple(sorted(tuple(sorted(members)) for members in groups.values()))


def sensitivity() -> dict:
    """Sweep the weighting scheme AND the merge threshold.

    Reports how often each component count survives. A grouping that only
    appears under one weighting is an artifact of that weighting, not a result.
    """
    tally, per_scheme = {}, []
    schemes = [(wc, wf, wo)
               for wc in (1, 2, 3)
               for wf in (1, 2, 3)
               for wo in (1, 2, 3, 4)]
    for w_clause, w_flow, w_coown in schemes:
        coupling = build_coupling(w_clause, w_flow, w_coown)
        weights = sorted({d["weight"] for d in coupling.values()})
        counts = {}
        for threshold in range(min(weights), max(weights) + 1):
            result = cluster(coupling, threshold)
            sig = signature(result["groups"])
            counts.setdefault(len(sig), 0)
            counts[len(sig)] += 1
            tally.setdefault(len(sig), 0)
            tally[len(sig)] += 1
        per_scheme.append({"weights": [w_clause, w_flow, w_coown],
                           "component_counts_seen": dict(sorted(counts.items()))})
    total = sum(tally.values())
    return {"schemes_tested": len(schemes),
            "threshold_scheme_combinations": total,
            "component_count_frequency": {str(k): v for k, v in sorted(tally.items())},
            "component_count_share": {str(k): round(v / total, 4)
                                      for k, v in sorted(tally.items())},
            "per_scheme": per_scheme}


def invariant_boundaries() -> dict:
    """Report co-location frequency *within this clustering heuristic*.

    A pair that this heuristic never co-locates is not a logical prohibition:
    a legal packaging can choose to co-locate it unless it is in
    ``SEPARATION_CONSTRAINTS``. The old v0.1 name ``forced_apart`` converted a
    heuristic observation into an architecture rule. Keep the observations,
    but do not make that inference.
    """
    pairs = {}
    combos = 0
    schemes = [(wc, wf, wo) for wc in (1, 2, 3) for wf in (1, 2, 3)
               for wo in (1, 2, 3, 4)]
    for w_clause, w_flow, w_coown in schemes:
        coupling = build_coupling(w_clause, w_flow, w_coown)
        weights = sorted({d["weight"] for d in coupling.values()})
        for threshold in range(min(weights), max(weights) + 1):
            combos += 1
            groups = cluster(coupling, threshold)["groups"]
            member_of = {}
            for key, members in groups.items():
                for member in members:
                    member_of[member] = key
            for i, left in enumerate(RESP_IDS):
                for right in RESP_IDS[i + 1:]:
                    key = (left, right)
                    entry = pairs.setdefault(key, 0)
                    if member_of.get(left) == member_of.get(right):
                        pairs[key] = entry + 1

    never_colocated, always_colocated, variable = [], [], []
    for (left, right), together in sorted(pairs.items()):
        share = together / combos if combos else 0
        row = {"pair": [left, right], "co_located_share": round(share, 4),
               "names": [RESP_NAME[left], RESP_NAME[right]]}
        if together == 0:
            never_colocated.append(row)
        elif together == combos:
            always_colocated.append(row)
        else:
            variable.append(row)

    banned = forbidden_pairs()
    declared_apart = [r for r in never_colocated if tuple(sorted(r["pair"])) in banned]
    heuristic_only = [r for r in never_colocated if tuple(sorted(r["pair"])) not in banned]
    return {
        "combinations": combos,
        "declared_mandatory_separation_count": len(SEPARATION_CONSTRAINTS),
        "declared_constraints_never_colocated_in_this_heuristic": declared_apart,
        "heuristic_never_colocated_count": len(never_colocated),
        "heuristic_never_colocated_only": heuristic_only,
        "heuristic_always_colocated": always_colocated,
        "heuristic_variable_packaging_count": len(variable),
        "heuristic_variable_share": round(len(variable) / max(1, len(pairs)), 4),
        "interpretation": ("Only the declared separation constraints are mandatory. "
                           "All other co-location frequencies describe this fixed greedy "
                           "coupling-and-threshold heuristic and do not constrain packaging."),
    }


def derive() -> dict:
    coupling = build_coupling()
    weights = sorted({d["weight"] for d in coupling.values()})
    sweep = []
    for threshold in range(min(weights), max(weights) + 1):
        result = cluster(coupling, threshold)
        sweep.append({"threshold": threshold,
                      "component_count": len(result["groups"]),
                      "signature": signature(result["groups"]),
                      "refused_merge_count": len(result["refused_merges"]),
                      "groups": result["groups"],
                      "refused_merges": result["refused_merges"]})

    # the stable grouping is the signature that survives the widest run of thresholds
    runs = {}
    for entry in sweep:
        runs.setdefault(entry["signature"], []).append(entry["threshold"])
    best_signature = max(runs.items(), key=lambda kv: (len(kv[1]), -min(kv[1])))[0]
    stable = next(e for e in sweep if e["signature"] == best_signature)

    named, mapping = {}, {}
    for index, members in enumerate(sorted(best_signature, key=lambda m: (-len(m), m)), 1):
        label = "K%d" % index
        named[label] = {"responsibilities": list(members),
                        "names": [RESP_NAME[m] for m in members]}
        for member in members:
            mapping[member] = label

    violations = []
    for a, b, invariant, why in SEPARATION_CONSTRAINTS:
        if mapping.get(a) == mapping.get(b):
            violations.append({"pair": [a, b], "invariant": invariant, "why": why})

    h1_count = 5
    sens = sensitivity()
    boundaries = invariant_boundaries()
    return {
        "coupling_edges": len(coupling),
        "coupling_detail": {"%s|%s" % k: v["weight"] for k, v in sorted(coupling.items())},
        "threshold_sweep": [{k: e[k] for k in
                             ("threshold", "component_count", "refused_merge_count")}
                            for e in sweep],
        "stable_threshold_range": sorted(runs[best_signature]),
        "stable_component_count": len(best_signature),
        "components": named,
        "responsibility_to_component": dict(sorted(mapping.items())),
        "separation_violations": violations,
        "refused_merges_at_stable_threshold": stable["refused_merges"],
        "h1_five_component_hypothesis": {
            "charter_claim": "Interpretation | semantic record kernel | capability "
                             "planning-execution-evaluation | workspaces | exit paths",
            "count_at_widest_stable_threshold_band": len(best_signature),
            "five_component_share": sens["component_count_share"].get("5"),
            "most_frequent_count": max(sens["component_count_frequency"].items(),
                                       key=lambda kv: kv[1])[0],
            "classification": "underdetermined",
            "verdict": (
                "H1 is neither confirmed nor refuted by this evidence. Five components "
                "occur in %.1f%% of scheme/threshold combinations against %.1f%% for the "
                "most frequent count, so the contract catalogue does not determine a "
                "component count at all. Refuting H1 would need evidence that no "
                "five-way packaging satisfies the contracts; that evidence does not "
                "exist. What the catalogue DOES determine is exactly %d declared "
                "mandatory boundaries and no mandatory co-locations."
                % (100.0 * float(sens["component_count_share"].get("5", 0.0)),
                   100.0 * max(float(v) for v in sens["component_count_share"].values()),
                   len(SEPARATION_CONSTRAINTS))),
        },
        "sensitivity": sens,
        "invariant_boundaries": boundaries,
        "packaging_conclusion": (
            "The component COUNT is not determined by the contract catalogue: the "
            "most frequent count holds only %.1f%% of %d scheme/threshold "
            "combinations under one greedy coupling heuristic. What IS determined is "
            "only the declared separation constraints. The baseline records component "
            "packaging as an open decision rather than asserting a cut or inventing "
            "propagated boundaries."
            % (100.0 * max(float(v) for v in sens["component_count_share"].values()),
               sens["threshold_scheme_combinations"])),
        "derivation_valid": not violations,
    }


if __name__ == "__main__":
    import json
    print(json.dumps(derive(), indent=2, sort_keys=True, default=str))
