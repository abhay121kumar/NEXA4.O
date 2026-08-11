#pragma once
// ---------------------------------------------------------------------------
// stimset.hpp — Stage C: the full Q1 stimulus set.
//
//   seeded sampling of 30 PRIMARY variants (plausible stands spanning the
//   behavior classes stable / rocks_small / rocks_large; never tips, never
//   slides — those are calibration-grade failures)
// + 3 fixed CALIBRATION variants (obviously defective; never proposals,
//   never in primary pairs, SD-9/SD-15)
// + machine-separation S-score over all 435 primary pairs
//   (SD-8: S measures MACHINE-VISIBLE design-space separation, never claimed
//   as subjective difficulty; strata are low/medium/high SEPARATION)
// + 120-pair list: 40 per stratum, every primary appearing ~8 times,
//   connected comparison graph, side assignment balanced
// + 18 within-session repeat pairs (6 per stratum)
// + 8 calibration trials (defective vs mid-range primary)
// + manifest.json with parameters, behavior, hashes — the analysis-ready,
//   freeze-ready record (design v4 §3, §8, §9)
//
// Everything is a deterministic function of the master seed: sampling uses
// only det_rng helpers on raw mt19937 draws in a fixed order.
// ---------------------------------------------------------------------------

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <functional>
#include <numeric>
#include <string>
#include <vector>

#include "json.hpp"
#include "common/debug_log.hpp"
#include "common/det_rng.hpp"
#include "common/sha256.hpp"
#include "common/stand.hpp"
#include "common/timeline.hpp"

// ---------------------------------------------------------- sampling space --
// Parameter ranges (mm / deg). Fixed pre-hoc; recorded in the manifest.
struct ParamRange { double lo, hi; };
inline constexpr ParamRange PR_BASE_W{60, 110}, PR_BASE_D{55, 105}, PR_BASE_T{3, 7},
    PR_TILT{55, 75}, PR_SUP_LEN{90, 130}, PR_SUP_T{4, 8}, PR_LIP_T{4, 8},
    PR_SLOT_W{8, 18};  // slot present with p=0.7, else 0
// lip_h is sampled ABOVE the slide threshold (primaries must hold the phone)
inline constexpr double LIP_H_MAX = 28.0, LIP_MARGIN = 1.5;

// Class quotas for the 30 primaries: at least 9 in each of the three classes,
// 3 free — guarantees the pool spans consequences (design v4 §3).
inline constexpr int QUOTA_MIN[3] = {9, 9, 9};  // [rocks_large, rocks_small, stable]
inline constexpr int N_PRIMARY = 30, N_CAL = 3;

// S-score weights (fixed pre-hoc, hash-pinned via the manifest; SD-8).
inline constexpr double S_W_OUTCOME = 0.5, S_W_PARAM = 0.5;

// One generated variant: parameters + measured mass properties + behavior +
// the mesh (kept for STL export and rendering).
struct VariantRec {
    StandParams p;
    VolumeCom vc;
    Behavior b;
    manifold::MeshGL mesh;
    std::string role;  // "primary" | "calibration"
};

// class index for quotas/S-score: rocks_large=0, rocks_small=1, stable=2
inline int class_ix(Outcome o) {
    if (o == Outcome::ROCKS_LARGE) return 0;
    if (o == Outcome::ROCKS_SMALL) return 1;
    return 2;  // STABLE (tips never reaches the primary pool)
}

// ------------------------------------------------------- variant sampling --
// sample_primaries() — seeded rejection sampling until the quotas are met.
// Returns false if the space cannot fill the quotas within the attempt cap.
inline bool sample_primaries(std::mt19937& rng, std::vector<VariantRec>& out) {
    int need[3] = {QUOTA_MIN[0], QUOTA_MIN[1], QUOTA_MIN[2]};
    int flex = N_PRIMARY - need[0] - need[1] - need[2];
    int attempts = 0;
    while (int(out.size()) < N_PRIMARY && attempts < 30000) {
        ++attempts;
        StandParams p;
        p.base_w = det_range(rng, PR_BASE_W.lo, PR_BASE_W.hi);
        p.base_d = det_range(rng, PR_BASE_D.lo, PR_BASE_D.hi);
        p.base_t = det_range(rng, PR_BASE_T.lo, PR_BASE_T.hi);
        p.tilt_deg = det_range(rng, PR_TILT.lo, PR_TILT.hi);
        p.sup_len = det_range(rng, PR_SUP_LEN.lo, PR_SUP_LEN.hi);
        p.sup_t = det_range(rng, PR_SUP_T.lo, PR_SUP_T.hi);
        p.lip_t = det_range(rng, PR_LIP_T.lo, PR_LIP_T.hi);
        p.slot_w = (det_unit(rng) < 0.7) ? det_range(rng, PR_SLOT_W.lo, PR_SLOT_W.hi) : 0.0;
        const double slide_min = 2.0 + 16.0 * std::cos(p.tilt_deg * 3.14159265358979 / 180.0);
        p.lip_h = det_range(rng, slide_min + LIP_MARGIN, LIP_H_MAX);

        manifold::Manifold solid = build_stand(p);
        if (solid.Status() != manifold::Manifold::Error::NoError) continue;
        manifold::MeshGL mesh = solid.GetMeshGL();
        const VolumeCom vc = mesh_volume_com(mesh);
        const Behavior b = compute_behavior(p, vc);
        if (b.tips || b.slides) continue;  // calibration-grade: not a proposal

        const int c = class_ix(b.outcome);
        if (need[c] > 0) --need[c];
        else if (flex > 0) --flex;
        else continue;  // class full — keep searching for what's missing

        VariantRec v;
        char id[8];
        std::snprintf(id, sizeof(id), "v%03d", int(out.size()) + 1);
        v.p = p;
        v.p.id = id;
        v.vc = vc;
        v.b = b;
        v.mesh = std::move(mesh);
        v.role = "primary";
        out.push_back(std::move(v));
    }
    DebugLog::info("primary sampling: " + std::to_string(out.size()) + "/30 accepted in " +
                   std::to_string(attempts) + " attempts");
    return int(out.size()) == N_PRIMARY;
}

// make_calibration() — three fixed, obviously defective stands (SD-9): one
// falls at rest, one drops the phone (no lip to speak of), one tips at the
// tap. Deterministic constants, no sampling.
inline bool make_calibration(std::vector<VariantRec>& out) {
    StandParams cal[3];
    cal[0].id = "cal-1";  // statically unstable: tiny shallow base, long recline
    cal[0].base_w = 60; cal[0].base_d = 40; cal[0].base_t = 3;
    cal[0].tilt_deg = 50; cal[0].sup_len = 130; cal[0].sup_t = 4;
    cal[0].lip_h = 14; cal[0].lip_t = 4; cal[0].slot_w = 0;
    cal[1].id = "cal-2";  // phone slides straight out: lip far below threshold
    cal[1].base_w = 90; cal[1].base_d = 85; cal[1].base_t = 5;
    cal[1].tilt_deg = 58; cal[1].sup_len = 110; cal[1].sup_t = 6;
    cal[1].lip_h = 3; cal[1].lip_t = 5; cal[1].slot_w = 12;
    cal[2].id = "cal-3";  // tips from the tap: very shallow base, tall upright phone
    cal[2].base_w = 65; cal[2].base_d = 38; cal[2].base_t = 3;
    cal[2].tilt_deg = 77; cal[2].sup_len = 128; cal[2].sup_t = 4;
    cal[2].lip_h = 12; cal[2].lip_t = 5; cal[2].slot_w = 0;

    for (const auto& p : cal) {
        manifold::Manifold solid = build_stand(p);
        if (solid.Status() != manifold::Manifold::Error::NoError) return false;
        VariantRec v;
        v.p = p;
        v.mesh = solid.GetMeshGL();
        v.vc = mesh_volume_com(v.mesh);
        v.b = compute_behavior(p, v.vc);
        v.role = "calibration";
        DebugLog::info(std::string(p.id) + ": " + outcome_name(v.b.outcome) +
                       (v.b.slides ? " + slides" : ""));
        if (!v.b.tips && !v.b.slides) return false;  // must be defective
        out.push_back(std::move(v));
    }
    return true;
}

// ------------------------------------------------------------ S-score/pairs --
// param_dist() — normalized design-space distance: each parameter scaled by
// its sampling range, Euclidean over the 9 dimensions, divided by sqrt(9).
inline double param_dist(const StandParams& a, const StandParams& b) {
    auto n = [](double d, const ParamRange& r) { return d / (r.hi - r.lo); };
    const double d[9] = {
        n(a.base_w - b.base_w, PR_BASE_W), n(a.base_d - b.base_d, PR_BASE_D),
        n(a.base_t - b.base_t, PR_BASE_T), n(a.tilt_deg - b.tilt_deg, PR_TILT),
        n(a.sup_len - b.sup_len, PR_SUP_LEN), n(a.sup_t - b.sup_t, PR_SUP_T),
        n(a.lip_h - b.lip_h, {2.0, LIP_H_MAX}), n(a.lip_t - b.lip_t, PR_LIP_T),
        n(a.slot_w - b.slot_w, {0.0, PR_SLOT_W.hi})};
    double s = 0;
    for (double x : d) s += x * x;
    return std::sqrt(s) / 3.0;  // sqrt(9) = 3
}

// s_score() — machine-separation: behavior-outcome distance + parameter
// distance (SD-8: machine-visible only, no subjective-difficulty claim).
inline double s_score(const VariantRec& a, const VariantRec& b) {
    const double od = std::abs(class_ix(a.b.outcome) - class_ix(b.b.outcome)) / 2.0;
    return S_W_OUTCOME * od + S_W_PARAM * param_dist(a.p, b.p);
}

struct PairRec {
    int a = 0, b = 0;      // variant indices (0-based into the primary list)
    double s = 0;
    int stratum = 0;       // 0 = low, 1 = medium, 2 = high separation
    int left = 0, right = 0;
    bool is_repeat = false;
};

inline const char* stratum_name(int s) {
    return s == 0 ? "low_sep" : s == 1 ? "med_sep" : "high_sep";
}

// build_pairs() — the pre-registered pair design: 40 per separation stratum,
// degree cap 8 per variant (240 slots / 30 variants), connected graph.
// Greedy with seeded restarts; relaxes the cap to 9 only if the strict
// design cannot be found (recorded by the caller via the degree histogram).
inline bool build_pairs(std::mt19937& rng, const std::vector<VariantRec>& vars,
                        std::vector<PairRec>& out, std::vector<int>& degrees) {
    // all 435 pairs, stratified by S terciles
    struct Cand { int a, b; double s; };
    std::vector<Cand> all;
    for (int i = 0; i < N_PRIMARY; ++i)
        for (int j = i + 1; j < N_PRIMARY; ++j)
            all.push_back({i, j, s_score(vars[i], vars[j])});
    std::vector<int> order(all.size());
    std::iota(order.begin(), order.end(), 0);
    std::sort(order.begin(), order.end(),
              [&](int x, int y) { return all[x].s < all[y].s; });
    std::vector<int> stratum_of(all.size());
    for (size_t r = 0; r < order.size(); ++r)
        stratum_of[order[r]] = int(r * 3 / order.size());  // 0 low .. 2 high

    std::vector<std::vector<int>> by_stratum(3);
    for (size_t k = 0; k < all.size(); ++k) by_stratum[stratum_of[k]].push_back(int(k));

    auto attempt = [&](int cap) -> bool {
        out.clear();
        degrees.assign(N_PRIMARY, 0);
        // ONE globally shuffled pass with per-stratum quotas: consuming the
        // degree budget evenly across strata (a stratum-by-stratum fill
        // exhausts variant capacity before the last stratum gets its 40).
        std::vector<int> list(all.size());
        std::iota(list.begin(), list.end(), 0);
        det_shuffle(rng, list);
        int taken[3] = {0, 0, 0};
        for (int k : list) {
            const int s = stratum_of[size_t(k)];
            if (taken[s] == 40) continue;
            const Cand& c = all[size_t(k)];
            if (degrees[c.a] >= cap || degrees[c.b] >= cap) continue;
            PairRec pr;
            pr.a = c.a; pr.b = c.b; pr.s = c.s; pr.stratum = s;
            out.push_back(pr);
            ++degrees[c.a]; ++degrees[c.b]; ++taken[s];
            if (taken[0] == 40 && taken[1] == 40 && taken[2] == 40) break;
        }
        if (taken[0] != 40 || taken[1] != 40 || taken[2] != 40) return false;
        // connectivity (union-find)
        std::vector<int> root(N_PRIMARY);
        std::iota(root.begin(), root.end(), 0);
        std::function<int(int)> find = [&](int x) {
            while (root[x] != x) x = root[x] = root[root[x]];
            return x;
        };
        for (const auto& pr : out) root[find(pr.a)] = find(pr.b);
        for (int i = 1; i < N_PRIMARY; ++i)
            if (find(i) != find(0)) return false;
        return true;
    };

    for (int r = 0; r < 300; ++r)
        if (attempt(8)) { DebugLog::info("pair design found with strict degree cap 8"); return true; }
    for (int r = 0; r < 300; ++r)
        if (attempt(9)) { DebugLog::warn("pair design needed relaxed degree cap 9"); return true; }
    return false;
}

// assign_sides() — greedy left/right balance: the endpoint with fewer left
// appearances goes left; ties broken by a seeded coin.
inline void assign_sides(std::mt19937& rng, std::vector<PairRec>& pairs) {
    std::vector<int> lefts(N_PRIMARY, 0);
    for (auto& pr : pairs) {
        bool a_left;
        if (lefts[pr.a] != lefts[pr.b]) a_left = lefts[pr.a] < lefts[pr.b];
        else a_left = det_bounded(rng, 2) == 0;
        pr.left = a_left ? pr.a : pr.b;
        pr.right = a_left ? pr.b : pr.a;
        ++lefts[pr.left];
    }
}

// pick_repeats() — 6 per stratum, flagged on the pair records (presented a
// second time within Session 1, sides swapped, ≥20 trials apart — the
// session tool enforces spacing at plan time).
inline std::vector<int> pick_repeats(std::mt19937& rng, std::vector<PairRec>& pairs) {
    std::vector<int> repeat_ix;
    for (int s = 0; s < 3; ++s) {
        std::vector<int> ix;
        for (size_t k = 0; k < pairs.size(); ++k)
            if (pairs[k].stratum == s) ix.push_back(int(k));
        det_shuffle(rng, ix);
        for (int r = 0; r < 6; ++r) {
            pairs[size_t(ix[size_t(r)])].is_repeat = true;
            repeat_ix.push_back(ix[size_t(r)]);
        }
    }
    std::sort(repeat_ix.begin(), repeat_ix.end());
    return repeat_ix;
}

struct CalTrial { int cal; int primary; bool cal_left; };

// pick_cal_trials() — 8 calibration trials: each defective variant vs a
// seeded mid-range primary (stable or rocks_small), sides alternating.
inline std::vector<CalTrial> pick_cal_trials(std::mt19937& rng,
                                             const std::vector<VariantRec>& primaries) {
    std::vector<int> mids;
    for (int i = 0; i < N_PRIMARY; ++i)
        if (primaries[size_t(i)].b.outcome != Outcome::ROCKS_LARGE) mids.push_back(i);
    std::vector<CalTrial> out;
    for (int t = 0; t < 8; ++t)
        out.push_back({t % N_CAL, mids[det_bounded(rng, uint32_t(mids.size()))],
                       (t % 2) == 0});
    return out;
}

// ------------------------------------------------------------- serializing --
// variant_json() — the manifest record for one variant: full parameter state,
// measured properties, behavior consequences (machine-side ONLY — never shown
// to the participant, SD-15 rule 3).
inline nlohmann::ordered_json variant_json(int index, const VariantRec& v) {
    return {{"index", index},
            {"id", v.p.id},
            {"role", v.role},
            {"params",
             {{"base_w", v.p.base_w}, {"base_d", v.p.base_d}, {"base_t", v.p.base_t},
              {"tilt_deg", v.p.tilt_deg}, {"sup_len", v.p.sup_len}, {"sup_t", v.p.sup_t},
              {"lip_h", v.p.lip_h}, {"lip_t", v.p.lip_t}, {"slot_w", v.p.slot_w}}},
            {"mesh", {{"n_tris", v.mesh.triVerts.size() / 3},
                      {"volume_mm3", v.vc.volume_mm3}}},
            {"behavior",
             {{"outcome", outcome_name(v.b.outcome)}, {"tips", v.b.tips},
              {"slides", v.b.slides}, {"stand_mass_g", v.b.stand_mass_g},
              {"margin_front", v.b.margin_front}, {"margin_rear", v.b.margin_rear},
              {"crit_deg", v.b.crit_deg}, {"tap_rock_deg", v.b.tap_rock_deg},
              {"dist_rock_deg", v.b.dist_rock_deg}, {"wobble_decay", v.b.wobble_decay}}}};
}

// sampling_json() — variants + pairs as one deterministic JSON blob; used
// both for the manifest and for the determinism self-check (same seed must
// reproduce this byte-for-byte).
inline nlohmann::ordered_json sampling_json(const std::vector<VariantRec>& vars,
                                            const std::vector<PairRec>& pairs,
                                            const std::vector<int>& repeat_ix,
                                            const std::vector<CalTrial>& cal_trials) {
    nlohmann::ordered_json vj = nlohmann::ordered_json::array();
    for (size_t i = 0; i < vars.size(); ++i) vj.push_back(variant_json(int(i), vars[i]));
    nlohmann::ordered_json pj = nlohmann::ordered_json::array();
    for (size_t k = 0; k < pairs.size(); ++k) {
        const auto& pr = pairs[k];
        pj.push_back({{"pair_index", k}, {"a", vars[size_t(pr.a)].p.id},
                      {"b", vars[size_t(pr.b)].p.id},
                      {"left", vars[size_t(pr.left)].p.id},
                      {"right", vars[size_t(pr.right)].p.id},
                      {"s_score", pr.s}, {"stratum", stratum_name(pr.stratum)},
                      {"is_repeat", pr.is_repeat}});
    }
    nlohmann::ordered_json cj = nlohmann::ordered_json::array();
    for (const auto& c : cal_trials)
        cj.push_back({{"calibration", "cal-" + std::to_string(c.cal + 1)},
                      {"primary", vars[size_t(c.primary)].p.id},
                      {"cal_side", c.cal_left ? "left" : "right"}});
    return {{"variants", vj}, {"pairs", pj}, {"repeat_pair_indices", repeat_ix},
            {"calibration_trials", cj}};
}
