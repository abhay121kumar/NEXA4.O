// q1_generator — STAGE A (design v4 §10 step 3, first slice)
//
// Proves the geometry+behavior core end to end on this toolchain:
//   parameter state -> Manifold solid -> mass properties -> behavior rules
//   -> binary STL audit files
//
// Runs as a SELF-TEST over three deliberately different dev variants
// (stable / wobbly / tippy) and checks that:
//   1. every solid is watertight with no boolean errors (Manifold status)
//   2. volumes and tip margins are physically sane
//   3. the behavior classes come out in the designed order
//      (dev-stable better than dev-wobbly better than dev-tippy)
//   4. every STL writes and is non-trivial
// Exit code 0 = all checks pass. Everything is traced to the per-run debug
// log (SD-12) in logs\generator\.
//
// STAGE B added (strict scope per user, 2026-08-09): offline fixed-timestep
// rendering of the frozen 4D artifacts from the SAME parameter/behavior
// state. Stage B self-tests:
//   5. SHA-256 against FIPS test vectors
//   6. repeat-render of the same variant -> identical sequence hash
//   7. distinct variants -> distinct sequence hashes
//   8. perceptibility proxies: stable-vs-wobbly frames differ during the tap;
//      wobbly moves more than stable (human check = contact sheet)
//   9. hashes.json + contact sheet written
// NOT here (Stage C): variant sampling, S-score/strata, manifest, slicer check.

#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "json.hpp"
#include "common/debug_log.hpp"
#include "common/stand.hpp"
#include "q1_generator/scenario.hpp"
#include "q1_generator/stimset.hpp"

// raylib_trace_to_debug() — route raylib's internal messages into the debug
// file (same adapter as q1_session), installed before InitWindow.
static void raylib_trace_to_debug(int logLevel, const char* text, va_list args) {
    char buf[1024];
    std::vsnprintf(buf, sizeof(buf), text, args);
    const char* lvl = (logLevel >= 5) ? "ERROR" : (logLevel == 4) ? "WARN" : "INFO";
    DebugLog::write(std::string("RAYLIB-") + lvl, buf);
}

namespace fs = std::filesystem;

// check() — one named pass/fail assertion, traced to the debug log.
static int g_failures = 0;
static void check(bool ok, const std::string& what) {
    if (ok) DebugLog::info("PASS: " + what);
    else  { DebugLog::error("FAIL: " + what); ++g_failures; }
}

// mean_abs_diff() — mean absolute RGB difference (0..255) between two PNGs.
// Used only as an integrity floor: "the frames are not near-identical when
// they must differ". Human perceptibility is judged on the contact sheet.
static double mean_abs_diff(const std::string& a, const std::string& b) {
    Image ia = LoadImage(a.c_str()), ib = LoadImage(b.c_str());
    if (!ia.data || !ib.data || ia.width != ib.width || ia.height != ib.height) {
        if (ia.data) UnloadImage(ia);
        if (ib.data) UnloadImage(ib);
        return -1.0;
    }
    Color* ca = LoadImageColors(ia);
    Color* cb = LoadImageColors(ib);
    double sum = 0;
    const int n = ia.width * ia.height;
    for (int i = 0; i < n; ++i)
        sum += std::abs(int(ca[i].r) - int(cb[i].r)) + std::abs(int(ca[i].g) - int(cb[i].g)) +
               std::abs(int(ca[i].b) - int(cb[i].b));
    UnloadImageColors(ca);
    UnloadImageColors(cb);
    UnloadImage(ia);
    UnloadImage(ib);
    return sum / (3.0 * n);
}

// write_variant_artifacts() — everything one variant leaves on disk: frozen
// frame sequence, hashes.json, poses.json, STL audit solid. Returns the
// artifact hashes for the manifest.
struct VariantArtifacts {
    std::string sequence_sha256, poses_sha256, stl_sha256;
};
static VariantArtifacts write_variant_artifacts(RenderRig& rig, const SceneCam& cam,
                                                const VariantRec& v,
                                                const std::string& root) {
    VariantArtifacts out;
    const std::string dir = root + "/" + v.p.id;
    ArtifactHashes h = render_variant(rig, v.p, v.b, v.mesh, dir);
    out.sequence_sha256 = h.sequence_sha256;

    nlohmann::ordered_json hj{{"id", v.p.id}, {"n_frames", TL_TOTAL}, {"fps", TL_FPS},
                              {"orbit_frames", TL_ORBIT}, {"settle_frames", TL_SETTLE},
                              {"scenario_start", TL_SCN0}, {"width", ART_W}, {"height", ART_H},
                              {"camera", {{"az0_deg", cam.az0_deg}, {"el_deg", cam.el_deg},
                                          {"dist", cam.dist}, {"fovy", cam.fovy}}},
                              {"sequence_sha256", h.sequence_sha256},
                              {"frame_sha256", h.frame_sha256}};
    std::ofstream hf(dir + "/hashes.json");
    hf << hj.dump(1) << '\n';
    hf.close();

    nlohmann::ordered_json parr = nlohmann::ordered_json::array();
    for (int f = 0; f < TL_TOTAL; ++f) {
        const FramePose fp = pose_at_frame(v.p, v.b, f);
        parr.push_back({{"rock", fp.rock_deg}, {"shake", fp.shake_mm},
                        {"px", fp.phone_pos.x}, {"py", fp.phone_pos.y},
                        {"pz", fp.phone_pos.z}, {"recline", fp.phone_recline_deg},
                        {"on_stand", fp.phone_on_stand}, {"visible", fp.phone_visible},
                        {"fvis", fp.finger_visible}, {"fx", fp.finger_tip.x},
                        {"fy", fp.finger_tip.y}, {"fz", fp.finger_tip.z}});
    }
    nlohmann::ordered_json pj{{"schema", "nexa.q1.poses.v1"}, {"id", v.p.id},
                              {"base_d", v.p.base_d}, {"n_frames", TL_TOTAL},
                              {"poses", parr}};
    std::ofstream pf(dir + "/poses.json");
    pf << pj.dump() << '\n';
    pf.close();
    out.poses_sha256 = sha256_file_hex(dir + "/poses.json");

    const std::string stl = root + "/" + std::string(v.p.id) + ".stl";
    write_binary_stl(stl, v.mesh);
    out.stl_sha256 = sha256_file_hex(stl);
    return out;
}

// write_pool_sheet() — 6x6 grid of every variant at the post-tap frame: one
// quick human overview of the whole pool (inspection aid, not an artifact).
static bool write_pool_sheet(const std::string& root, const std::vector<VariantRec>& vars) {
    const int tw = 200, thh = 225, cols = 6;
    const int rows = (int(vars.size()) + cols - 1) / cols;
    Image sheet = GenImageColor(tw * cols, thh * rows, Color{30, 30, 30, 255});
    for (size_t i = 0; i < vars.size(); ++i) {
        const std::string p = root + "/" + std::string(vars[i].p.id) + "/frame_0168.png";
        Image cell = LoadImage(p.c_str());
        if (cell.data == nullptr) { UnloadImage(sheet); return false; }
        ImageResize(&cell, tw, thh);
        ImageDraw(&sheet, cell, {0, 0, float(cell.width), float(cell.height)},
                  {float(int(i) % cols * tw), float(int(i) / cols * thh), float(tw), float(thh)},
                  WHITE);
        UnloadImage(cell);
    }
    const bool ok = ExportImage(sheet, (root + "/stimset_sheet.png").c_str());
    UnloadImage(sheet);
    return ok;
}

// run_stimset() — Stage C: generate the full frozen stimulus set.
static int run_stimset(unsigned seed, bool no_render, const std::string& base) {
    const std::string root = base + "/stimuli/stimset-seed" + std::to_string(seed);
    std::error_code ec;
    fs::create_directories(root, ec);
    DebugLog::info("stimset root = " + root + ", seed = " + std::to_string(seed) +
                   (no_render ? " (no-render: sampling + checks only)" : ""));

    // generate() — the full deterministic sampling pass, restartable for the
    // determinism self-check. Draw order is fixed and documented here:
    // primaries -> pairs (with restarts) -> sides -> repeats -> cal trials.
    struct Gen {
        std::vector<VariantRec> vars;      // 30 primaries then 3 calibration
        std::vector<PairRec> pairs;
        std::vector<int> degrees, repeat_ix;
        std::vector<CalTrial> cal_trials;
        bool ok = false;
    };
    auto generate = [&](unsigned s) {
        Gen g;
        std::mt19937 rng(s);
        if (!sample_primaries(rng, g.vars)) return g;
        if (!build_pairs(rng, g.vars, g.pairs, g.degrees)) return g;
        assign_sides(rng, g.pairs);
        g.repeat_ix = pick_repeats(rng, g.pairs);
        g.cal_trials = pick_cal_trials(rng, g.vars);
        if (!make_calibration(g.vars)) return g;  // appended after primaries
        g.ok = true;
        return g;
    };

    Gen g = generate(seed);
    check(g.ok, "stimset generation completed (sampling, pairs, calibration)");
    if (!g.ok) return 1;

    // ---- design checks (all pre-registered constraints) ----
    int class_n[3] = {0, 0, 0};
    bool clean = true;
    for (int i = 0; i < N_PRIMARY; ++i) {
        ++class_n[class_ix(g.vars[size_t(i)].b.outcome)];
        clean = clean && !g.vars[size_t(i)].b.tips && !g.vars[size_t(i)].b.slides;
    }
    DebugLog::info("class mix: rocks_large=" + std::to_string(class_n[0]) +
                   " rocks_small=" + std::to_string(class_n[1]) +
                   " stable=" + std::to_string(class_n[2]));
    check(class_n[0] >= QUOTA_MIN[0] && class_n[1] >= QUOTA_MIN[1] && class_n[2] >= QUOTA_MIN[2],
          "class quotas met (>=9 per class)");
    check(clean, "no primary tips or slides (failures are calibration-only)");
    for (int c = 0; c < N_CAL; ++c) {
        const auto& v = g.vars[size_t(N_PRIMARY + c)];
        check(v.b.tips || v.b.slides, std::string(v.p.id) + " is defective (calibration-grade)");
    }
    int per_stratum[3] = {0, 0, 0};
    for (const auto& pr : g.pairs) ++per_stratum[pr.stratum];
    check(g.pairs.size() == 120 && per_stratum[0] == 40 && per_stratum[1] == 40 &&
              per_stratum[2] == 40,
          "pair design: 120 pairs, 40 per separation stratum");
    int dmin = 99, dmax = 0, dsum = 0;
    for (int d : g.degrees) { dmin = std::min(dmin, d); dmax = std::max(dmax, d); dsum += d; }
    DebugLog::info("degrees: min=" + std::to_string(dmin) + " max=" + std::to_string(dmax) +
                   " sum=" + std::to_string(dsum));
    check(dsum == 240 && dmin >= 7 && dmax <= 9, "appearances per variant within [7,9], sum 240");
    int rep_n[3] = {0, 0, 0};
    for (int k : g.repeat_ix) ++rep_n[g.pairs[size_t(k)].stratum];
    check(g.repeat_ix.size() == 18 && rep_n[0] == 6 && rep_n[1] == 6 && rep_n[2] == 6,
          "repeats: 18 total, 6 per stratum");
    check(g.cal_trials.size() == 8, "8 calibration trials");

    // determinism: the same seed must reproduce the identical design
    Gen g2 = generate(seed);
    check(g2.ok && sampling_json(g.vars, g.pairs, g.repeat_ix, g.cal_trials).dump() ==
                       sampling_json(g2.vars, g2.pairs, g2.repeat_ix, g2.cal_trials).dump(),
          "determinism: same seed reproduces the identical design byte-for-byte");

    nlohmann::ordered_json manifest{
        {"schema", "nexa.q1.manifest.v1"},
        {"created_utc", utc_now_iso8601_ms()},
        {"generator_version", "0.2.0-stageC"},
        {"seed", seed},
        {"s_score_weights", {{"w_outcome", S_W_OUTCOME}, {"w_param", S_W_PARAM}}},
        {"class_quota_min", {QUOTA_MIN[0], QUOTA_MIN[1], QUOTA_MIN[2]}},
        {"timeline", {{"fps", TL_FPS}, {"orbit_frames", TL_ORBIT},
                      {"settle_frames", TL_SETTLE}, {"scenario_start", TL_SCN0},
                      {"n_frames", TL_TOTAL}}},
        {"sampling", sampling_json(g.vars, g.pairs, g.repeat_ix, g.cal_trials)}};

    if (!no_render) {
        // ONE camera for the whole pool (SD-15 rule 5), frozen into the manifest
        std::vector<StandParams> ps;
        std::vector<Behavior> bs;
        for (const auto& v : g.vars) { ps.push_back(v.p); bs.push_back(v.b); }
        SceneCam cam = make_scene_cam(ps, bs);
        DebugLog::info("pool camera: dist=" + std::to_string(cam.dist) +
                       " target z=" + std::to_string(cam.target.z));
        manifest["camera"] = {{"az0_deg", cam.az0_deg}, {"el_deg", cam.el_deg},
                              {"dist", cam.dist}, {"fovy", cam.fovy},
                              {"target", {cam.target.x, cam.target.y, cam.target.z}}};

        SetTraceLogCallback(raylib_trace_to_debug);
        SetConfigFlags(FLAG_WINDOW_HIDDEN);
        InitWindow(320, 240, "q1_generator stimset");
        RenderRig rig;
        rig.init(cam);
        nlohmann::ordered_json arts;
        for (size_t i = 0; i < g.vars.size(); ++i) {
            const VariantArtifacts a = write_variant_artifacts(rig, cam, g.vars[i], root);
            arts[std::string(g.vars[i].p.id)] = {{"sequence_sha256", a.sequence_sha256},
                                                 {"poses_sha256", a.poses_sha256},
                                                 {"stl_sha256", a.stl_sha256}};
            check(!a.sequence_sha256.empty() && !a.stl_sha256.empty(),
                  std::string(g.vars[i].p.id) + ": artifacts written + hashed");
            DebugLog::info(std::string(g.vars[i].p.id) + " rendered (" +
                           std::to_string(i + 1) + "/" + std::to_string(g.vars.size()) + ")");
        }
        manifest["artifacts"] = arts;
        check(write_pool_sheet(root, g.vars), "pool sheet written (all variants, post-tap frame)");
        rig.deinit();
        CloseWindow();
    }

    // stimset id = content hash (computed before the id is inserted)
    const std::string content_hash = sha256_hex(manifest.dump().data(), manifest.dump().size());
    manifest["stimset_id"] = "stimset-" + content_hash.substr(0, 12);
    manifest["content_sha256"] = content_hash;
    std::ofstream mf(root + "/manifest.json");
    mf << manifest.dump(1) << '\n';
    mf.close();
    std::ofstream sf(root + "/manifest.sha256");
    sf << sha256_file_hex(root + "/manifest.json") << "  manifest.json\n";
    check(mf.good() && sf.good(), "manifest.json + manifest.sha256 written");
    DebugLog::info("stimset id: " + std::string(manifest["stimset_id"]));

    DebugLog::info("stimset finished: " + std::to_string(g_failures) + " failure(s)");
    return g_failures == 0 ? 0 : 1;
}

int main(int argc, char** argv) {
    bool stimset_mode = false, no_render = false;
    unsigned seed = 20260809;
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--stimset") == 0) stimset_mode = true;
        else if (std::strcmp(argv[i], "--no-render") == 0) no_render = true;
        else if (std::strcmp(argv[i], "--seed") == 0 && i + 1 < argc)
            seed = unsigned(std::strtoul(argv[++i], nullptr, 10));
    }

    const std::string base =
        "D:/personal project/NEXA-4/only_for_testing/future_testing";
    const std::string log_dir = base + "/logs/generator";
    const std::string out_dir = base + "/stimuli/dev";

    std::error_code ec;
    fs::create_directories(log_dir, ec);
    fs::create_directories(out_dir, ec);
    DebugLog::open(log_dir + "/debug_q1_generator_" + utc_run_stamp() + ".log",
                   std::string("q1_generator 0.2.0, mode=") +
                       (stimset_mode ? "stimset" : "dev-selftest"));
    if (stimset_mode) return run_stimset(seed, no_render, base);
    DebugLog::info("output dir = " + out_dir);

    // Three dev variants chosen to land in different behavior classes.
    // ---------------------------------------------------------------- id ----
    StandParams stable;   // wide deep base, moderate recline, solid lip
    stable.id = "dev-stable";
    stable.base_w = 100; stable.base_d = 100; stable.base_t = 6;
    stable.tilt_deg = 68; stable.sup_len = 105; stable.sup_t = 7;
    stable.lip_h = 18; stable.lip_t = 7; stable.slot_w = 14;

    StandParams wobbly;   // narrower base, more reclined, thinner everything
    wobbly.id = "dev-wobbly";
    wobbly.base_w = 70; wobbly.base_d = 62; wobbly.base_t = 4;
    wobbly.tilt_deg = 58; wobbly.sup_len = 120; wobbly.sup_t = 5;
    wobbly.lip_h = 12; wobbly.lip_t = 5; wobbly.slot_w = 12;

    StandParams tippy;    // calibration-grade: tiny shallow base, extreme recline
    tippy.id = "dev-tippy";
    tippy.base_w = 60; tippy.base_d = 40; tippy.base_t = 3;
    tippy.tilt_deg = 50; tippy.sup_len = 130; tippy.sup_t = 4;
    tippy.lip_h = 6; tippy.lip_t = 4; tippy.slot_w = 0;

    std::vector<StandParams> variants = {stable, wobbly, tippy};
    std::vector<Behavior> results;
    std::vector<manifold::MeshGL> meshes;  // kept for the Stage B render pass

    for (const auto& p : variants) {
        DebugLog::info("---- building variant '" + p.id + "' ----");

        // parameters -> solid geometry (watertight by construction)
        manifold::Manifold solid = build_stand(p);
        check(solid.Status() == manifold::Manifold::Error::NoError,
              p.id + ": Manifold status NoError");

        manifold::MeshGL mesh = solid.GetMeshGL();
        const size_t ntri = mesh.triVerts.size() / 3;
        DebugLog::info(p.id + ": mesh " + std::to_string(mesh.NumVert()) +
                       " verts, " + std::to_string(ntri) + " tris");
        check(ntri >= 12, p.id + ": mesh has a plausible triangle count");

        // mass properties measured from the actual mesh
        VolumeCom vc = mesh_volume_com(mesh);
        DebugLog::info(p.id + ": volume " + std::to_string(vc.volume_mm3 / 1000.0) +
                       " cm^3, CoM y=" + std::to_string(vc.com_y) +
                       " z=" + std::to_string(vc.com_z));
        check(vc.volume_mm3 > 5000.0 && vc.volume_mm3 < 500000.0,
              p.id + ": volume in sane range (5..500 cm^3)");
        check(vc.com_z > 0 && vc.com_z < p.sup_len,
              p.id + ": CoM height is inside the object envelope");

        // same parameter state -> temporal consequences
        Behavior b = compute_behavior(p, vc);
        results.push_back(b);
        meshes.push_back(mesh);
        DebugLog::info(p.id + ": stand " + std::to_string(b.stand_mass_g) +
                       " g, margins F/R " + std::to_string(b.margin_front) + "/" +
                       std::to_string(b.margin_rear) + " mm, tap_ratio " +
                       std::to_string(b.tap_ratio) + ", rock tap/dist " +
                       std::to_string(b.tap_rock_deg) + "/" +
                       std::to_string(b.dist_rock_deg) + " deg, crit " +
                       std::to_string(b.crit_deg) + " deg, decay " +
                       std::to_string(b.wobble_decay) + "/s, slides=" +
                       (b.slides ? "yes" : "no") + " -> " + outcome_name(b.outcome));

        // STL audit file: the variant is a real solid, not screen graphics
        const std::string stl = out_dir + "/" + p.id + ".stl";
        check(write_binary_stl(stl, mesh), p.id + ": STL written");
        check(fs::file_size(stl, ec) == 84 + 50ull * ntri,
              p.id + ": STL size matches triangle count exactly");
    }

    // exact designed classes: the three dev variants must land where designed,
    // otherwise the behavior scaffolding cannot spread 30 variants across classes
    check(results[0].outcome == Outcome::STABLE,
          "dev-stable classed STABLE (got " + std::string(outcome_name(results[0].outcome)) + ")");
    check(results[1].outcome == Outcome::ROCKS_LARGE,
          "dev-wobbly classed ROCKS_LARGE (got " + std::string(outcome_name(results[1].outcome)) + ")");
    check(results[2].outcome == Outcome::TIPS,
          "dev-tippy classed TIPS (got " + std::string(outcome_name(results[2].outcome)) + ")");
    check(!results[0].slides, "dev-stable does not slide");
    check(!results[1].slides, "dev-wobbly does not slide");
    check(results[2].slides, "dev-tippy slides (lip too small) — calibration-grade");

    // ====================== STAGE B: frozen 4D artifacts ======================
    DebugLog::info("==== STAGE B: offline fixed-timestep rendering ====");

    // 5. SHA-256 correctness against FIPS 180-4 test vectors
    check(sha256_hex("", 0) ==
              "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855",
          "sha256 of empty string matches FIPS vector");
    check(sha256_hex("abc", 3) ==
              "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad",
          "sha256 of 'abc' matches FIPS vector");

    // hidden window: we only need the GL context for offscreen render textures
    SetTraceLogCallback(raylib_trace_to_debug);
    SetConfigFlags(FLAG_WINDOW_HIDDEN);
    InitWindow(320, 240, "q1_generator offscreen");

    // ONE global camera framing from the envelope of ALL candidates (SD-15:
    // no per-variant zoom — real size differences must survive). At Stage C
    // this is recomputed over the full 33-variant pool and frozen.
    SceneCam scene_cam = make_scene_cam(variants, results);
    DebugLog::info("global camera: target y=" + std::to_string(scene_cam.target.y) +
                   " z=" + std::to_string(scene_cam.target.z) +
                   ", dist=" + std::to_string(scene_cam.dist) +
                   ", az=" + std::to_string(scene_cam.az0_deg) +
                   ", el=" + std::to_string(scene_cam.el_deg));
    RenderRig rig;
    rig.init(scene_cam);
    DebugLog::info("offscreen render rig ready (" + std::to_string(ART_W) + "x" +
                   std::to_string(ART_H) + ", " + std::to_string(TL_TOTAL) +
                   " frames @ " + std::to_string(TL_FPS) +
                   " steps/s: orbit " + std::to_string(TL_ORBIT) + " + settle " +
                   std::to_string(TL_SETTLE) + " + scenario " + std::to_string(SC_LEN) + ")");

    // render all dev variants (dev-stable twice for the repeat check)
    std::vector<std::string> dirs;
    std::vector<ArtifactHashes> hashes;
    for (size_t i = 0; i < variants.size(); ++i) {
        const std::string dir = out_dir + "/" + variants[i].id;
        dirs.push_back(dir);
        hashes.push_back(render_variant(rig, variants[i], results[i], meshes[i], dir));
        DebugLog::info(variants[i].id + ": rendered, sequence " +
                       hashes[i].sequence_sha256.substr(0, 16) + "…");
        check(int(hashes[i].frame_sha256.size()) == TL_TOTAL,
              variants[i].id + ": full frame count rendered");

        // hashes.json: the frozen-artifact record for this variant
        nlohmann::ordered_json hj{{"id", variants[i].id},
                                  {"n_frames", TL_TOTAL},
                                  {"fps", TL_FPS},
                                  {"orbit_frames", TL_ORBIT},
                                  {"settle_frames", TL_SETTLE},
                                  {"scenario_start", TL_SCN0},
                                  {"width", ART_W},
                                  {"height", ART_H},
                                  {"camera", {{"az0_deg", scene_cam.az0_deg},
                                              {"el_deg", scene_cam.el_deg},
                                              {"dist", scene_cam.dist},
                                              {"fovy", scene_cam.fovy}}},
                                  {"sequence_sha256", hashes[i].sequence_sha256},
                                  {"frame_sha256", hashes[i].frame_sha256}};
        std::ofstream hf(dir + "/hashes.json");
        hf << hj.dump(1) << '\n';
        check(hf.good(), variants[i].id + ": hashes.json written");

        // poses.json: the per-frame scene state (same pose_at_frame source the
        // renderer used), so the session's free view can reconstruct and
        // rotate the EXACT paused moment — phone, rock angle, finger and all.
        nlohmann::ordered_json parr = nlohmann::ordered_json::array();
        for (int f = 0; f < TL_TOTAL; ++f) {
            const FramePose fp = pose_at_frame(variants[i], results[i], f);
            parr.push_back({{"rock", fp.rock_deg}, {"shake", fp.shake_mm},
                            {"px", fp.phone_pos.x}, {"py", fp.phone_pos.y},
                            {"pz", fp.phone_pos.z}, {"recline", fp.phone_recline_deg},
                            {"on_stand", fp.phone_on_stand}, {"visible", fp.phone_visible},
                            {"fvis", fp.finger_visible}, {"fx", fp.finger_tip.x},
                            {"fy", fp.finger_tip.y}, {"fz", fp.finger_tip.z}});
        }
        nlohmann::ordered_json pj{{"schema", "nexa.q1.poses.v1"},
                                  {"id", variants[i].id},
                                  {"base_d", variants[i].base_d},
                                  {"n_frames", TL_TOTAL},
                                  {"poses", parr}};
        std::ofstream pf(dir + "/poses.json");
        pf << pj.dump() << '\n';
        check(pf.good(), variants[i].id + ": poses.json written");
    }

    // 6. repeat-render determinism: same variant, fresh pass -> same sequence
    ArtifactHashes repeat = render_variant(rig, variants[0], results[0], meshes[0],
                                           out_dir + "/dev-stable-repeat");
    check(repeat.sequence_sha256 == hashes[0].sequence_sha256,
          "repeat-render of dev-stable produces IDENTICAL sequence hash");

    // 7. distinct variants must not collide
    check(hashes[0].sequence_sha256 != hashes[1].sequence_sha256 &&
              hashes[1].sequence_sha256 != hashes[2].sequence_sha256,
          "distinct variants produce distinct sequence hashes");

    // 8. perceptibility proxies (integrity floors ONLY — pixel differences do
    // NOT prove human perceptibility; that is closed only by the human pilot)
    const double cross = mean_abs_diff(dirs[0] + "/frame_0175.png", dirs[1] + "/frame_0175.png");
    const double move_stable = mean_abs_diff(dirs[0] + "/frame_0167.png", dirs[0] + "/frame_0177.png");
    const double move_wobbly = mean_abs_diff(dirs[1] + "/frame_0167.png", dirs[1] + "/frame_0177.png");
    DebugLog::info("pixel diffs: stable-vs-wobbly@100 = " + std::to_string(cross) +
                   ", motion stable@92-102 = " + std::to_string(move_stable) +
                   ", motion wobbly@92-102 = " + std::to_string(move_wobbly));
    check(cross > 1.0, "stable vs wobbly differ visibly at the tap (mean diff > 1.0)");
    check(move_wobbly > move_stable,
          "wobbly moves more than stable during the tap rock (motion ordering)");

    // 9. contact sheet: orbit views + scenario beats (inspection aid)
    check(write_contact_sheet(out_dir + "/contact_sheet_dev.png", dirs,
                              {10, 30, 45, TL_SCN0 + 20, TL_SCN0 + 44, TL_SCN0 + 93,
                               TL_SCN0 + 122, TL_SCN0 + 150}),
          "contact sheet written (variants x key frames)");

    rig.deinit();
    CloseWindow();

    DebugLog::info("self-test finished: " + std::to_string(g_failures) + " failure(s)");
    return g_failures == 0 ? 0 : 1;
}
