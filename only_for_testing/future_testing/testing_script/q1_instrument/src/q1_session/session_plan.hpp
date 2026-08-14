#pragma once
// ---------------------------------------------------------------------------
// session_plan.hpp — build ONE session's complete, materialized trial plan
// from the stimulus manifest + a master seed. Pure logic, no UI: everything
// here is deterministic (det_rng on raw mt19937 only) and fully logged into
// session_start.planned_order, so the replay check can re-derive it.
//
// Session structure (design v4 §5):
//   preview reel   30 primaries, shuffled            (equalize exposure)
//   practice       5 pairwise trials, phase=practice (discarded; pairs NOT
//                                                     from the designed 120)
//   keep/reject    30 primaries, shuffled            (secondary measure)
//   pairwise       146 trials = 120 primary + 18 repeats + 8 calibration,
//                  shuffled; each repeat >=20 trials after its first
//                  presentation, sides swapped; break at the midpoint
// ---------------------------------------------------------------------------

#include <algorithm>
#include <map>
#include <random>
#include <set>
#include <string>
#include <vector>

#include "json.hpp"
#include "common/det_rng.hpp"

struct PlanTrial {
    std::string type;          // "pairwise" | "calibration"
    std::string left, right;   // stim ids as displayed
    int pair_index = -1;       // manifest pair index (-1: practice/calibration)
    std::string stratum;       // low_sep / med_sep / high_sep ("" otherwise)
    double s_score = 0.0;
    bool is_repeat = false;    // true on the SECOND presentation (sides swapped)
    std::string cal_expected;  // calibration only: side of the non-defective stand
};

struct SessionPlan {
    bool ok = false;
    std::string error;
    std::vector<std::string> preview;      // 30 primary ids
    std::vector<PlanTrial> practice;       // 5
    std::vector<std::string> keep_reject;  // 30 primary ids
    std::vector<PlanTrial> pairwise;       // 146
    int break_after = 73;                  // pairwise trial index for the break
};

// build_session_plan() — deterministic draw order: preview shuffle ->
// keep/reject shuffle -> practice pair picks -> main shuffle -> repeat
// insertions. Changing this order changes every session: never reorder.
inline SessionPlan build_session_plan(const nlohmann::json& m, unsigned seed) {
    SessionPlan plan;
    std::mt19937 rng(seed);

    std::vector<std::string> prim;
    for (const auto& v : m["sampling"]["variants"])
        if (v["role"] == "primary") prim.push_back(v["id"].get<std::string>());
    if (prim.size() != 30) { plan.error = "manifest: expected 30 primaries"; return plan; }

    plan.preview = prim;
    det_shuffle(rng, plan.preview);
    plan.keep_reject = prim;
    det_shuffle(rng, plan.keep_reject);

    // designed pair set (for practice exclusion) + the base pairwise trials
    std::set<std::pair<std::string, std::string>> designed;
    std::vector<PlanTrial> base;
    for (const auto& p : m["sampling"]["pairs"]) {
        PlanTrial t;
        t.type = "pairwise";
        t.left = p["left"].get<std::string>();
        t.right = p["right"].get<std::string>();
        t.pair_index = p["pair_index"].get<int>();
        t.stratum = p["stratum"].get<std::string>();
        t.s_score = p["s_score"].get<double>();
        base.push_back(t);
        const std::string a = p["a"].get<std::string>(), b = p["b"].get<std::string>();
        designed.insert({std::min(a, b), std::max(a, b)});
    }
    if (base.size() != 120) { plan.error = "manifest: expected 120 pairs"; return plan; }

    // practice: 5 pairs OUTSIDE the designed 120 (no double exposure of
    // designed pairs before their real trial), random sides
    std::set<std::pair<std::string, std::string>> used;
    while (plan.practice.size() < 5) {
        const uint32_t i = det_bounded(rng, 30), j = det_bounded(rng, 30);
        if (i == j) continue;
        const auto key = std::make_pair(std::min(prim[i], prim[j]), std::max(prim[i], prim[j]));
        if (designed.count(key) || used.count(key)) continue;
        used.insert(key);
        PlanTrial t;
        t.type = "pairwise";
        const bool a_left = det_bounded(rng, 2) == 0;
        t.left = a_left ? prim[i] : prim[j];
        t.right = a_left ? prim[j] : prim[i];
        plan.practice.push_back(t);
    }

    // calibration trials from the manifest (expected side = the primary)
    for (const auto& c : m["sampling"]["calibration_trials"]) {
        PlanTrial t;
        t.type = "calibration";
        const std::string cal = c["calibration"].get<std::string>();
        const std::string primary = c["primary"].get<std::string>();
        const bool cal_left = c["cal_side"].get<std::string>() == "left";
        t.left = cal_left ? cal : primary;
        t.right = cal_left ? primary : cal;
        t.cal_expected = cal_left ? "right" : "left";
        base.push_back(t);
    }

    det_shuffle(rng, base);  // 128 trials: 120 primary + 8 calibration

    // repeats: re-present each flagged pair >=20 trials after its FIRST
    // occurrence, sides swapped. Insertions only ever add trials, so an
    // already-satisfied gap can only grow.
    std::vector<int> repeat_pairs;
    for (const auto& p : m["sampling"]["pairs"])
        if (p["is_repeat"].get<bool>()) repeat_pairs.push_back(p["pair_index"].get<int>());
    std::sort(repeat_pairs.begin(), repeat_pairs.end());  // fixed processing order

    std::vector<PlanTrial> list = base;

    // Originals of repeat pairs must not sit in the LAST 21 slots — appending
    // the repeat there could never reach the >=20-trial gap. Relocate any
    // tail-dwelling repeat original by swapping it with a det-chosen
    // non-repeat trial earlier in the list.
    {
        std::set<int> repeat_set(repeat_pairs.begin(), repeat_pairs.end());
        const int tail = int(list.size()) - 21;
        for (int pix : repeat_pairs) {
            int pos = -1;
            for (size_t k = 0; k < list.size(); ++k)
                if (list[k].pair_index == pix) { pos = int(k); break; }
            if (pos >= tail) {
                for (;;) {
                    const int t = int(det_bounded(rng, uint32_t(tail)));
                    const bool target_is_repeat_original =
                        list[size_t(t)].pair_index >= 0 &&
                        repeat_set.count(list[size_t(t)].pair_index) > 0;
                    if (!target_is_repeat_original) {
                        std::swap(list[size_t(pos)], list[size_t(t)]);
                        break;
                    }
                }
            }
        }
    }

    for (int pix : repeat_pairs) {
        int pos = -1;
        for (size_t k = 0; k < list.size(); ++k)
            if (list[k].pair_index == pix && !list[k].is_repeat) { pos = int(k); break; }
        if (pos < 0) { plan.error = "repeat pair not found in base list"; return plan; }
        PlanTrial r = list[size_t(pos)];
        std::swap(r.left, r.right);  // deterministic side swap on the repeat
        r.is_repeat = true;
        const int lo = pos + 21;  // gap of >=20 trials between the two showings
        int slot;
        if (lo >= int(list.size())) slot = int(list.size());
        else slot = lo + int(det_bounded(rng, uint32_t(int(list.size()) + 1 - lo)));
        list.insert(list.begin() + slot, r);
    }
    plan.pairwise = list;
    plan.break_after = int(plan.pairwise.size()) / 2;
    plan.ok = true;
    return plan;
}

// verify_plan() — every pre-registered structural constraint, checked on the
// materialized plan (belt and braces: the builder above should already
// guarantee these).
inline bool verify_plan(const SessionPlan& p, std::string& err) {
    if (p.pairwise.size() != 146) { err = "pairwise != 146"; return false; }
    int n_primary = 0, n_repeat = 0, n_cal = 0;
    std::map<int, int> first_pos, repeat_pos;
    for (size_t k = 0; k < p.pairwise.size(); ++k) {
        const auto& t = p.pairwise[k];
        if (t.type == "calibration") ++n_cal;
        else if (t.is_repeat) { ++n_repeat; repeat_pos[t.pair_index] = int(k); }
        else { ++n_primary; first_pos[t.pair_index] = int(k); }
    }
    if (n_primary != 120 || n_repeat != 18 || n_cal != 8) { err = "trial counts wrong"; return false; }
    for (const auto& [pix, rp] : repeat_pos) {
        if (!first_pos.count(pix)) { err = "repeat without first showing"; return false; }
        if (rp - first_pos[pix] < 20) { err = "repeat gap < 20 trials"; return false; }
        const auto& f = p.pairwise[size_t(first_pos[pix])];
        const auto& r = p.pairwise[size_t(rp)];
        if (f.left != r.right || f.right != r.left) { err = "repeat sides not swapped"; return false; }
    }
    if (p.preview.size() != 30 || p.keep_reject.size() != 30) { err = "preview/keep_reject != 30"; return false; }
    if (p.practice.size() != 5) { err = "practice != 5"; return false; }
    return true;
}

// plan_json() — the fully materialized order for session_start.planned_order
// (replay check: seed + protocol must re-derive exactly this).
inline nlohmann::ordered_json plan_json(const SessionPlan& p) {
    nlohmann::ordered_json pw = nlohmann::ordered_json::array();
    for (const auto& t : p.pairwise)
        pw.push_back({{"type", t.type}, {"left", t.left}, {"right", t.right},
                      {"pair_index", t.pair_index}, {"stratum", t.stratum},
                      {"is_repeat", t.is_repeat}});
    nlohmann::ordered_json pr = nlohmann::ordered_json::array();
    for (const auto& t : p.practice) pr.push_back({{"left", t.left}, {"right", t.right}});
    return {{"preview", p.preview}, {"practice", pr}, {"keep_reject", p.keep_reject},
            {"pairwise", pw}, {"break_after", p.break_after}};
}
