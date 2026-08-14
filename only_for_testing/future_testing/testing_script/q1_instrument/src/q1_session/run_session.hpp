#pragma once
// ---------------------------------------------------------------------------
// run_session.hpp — the FULL Q1 session (design v4 §5, build step 4):
//
//   verify stimuli against manifest hashes (refuse on mismatch)
//   -> preview reel (30 primaries)   -> practice (5 pairwise, discarded)
//   -> keep/reject block (30)        -> pairwise block (146, break midway)
//   -> calibration gate + session_end
//
// Presentation is ALWAYS the confirmatory one (SD-15): mandatory complete
// first playback at 1x, then Pause/Replay only; no scrub/step/labels; live
// status says WHAT happens, never what it means.
//
// --turbo (selftest only): 30x clock + scripted auto-verdicts, so the whole
// pipeline can be exercised end-to-end in ~2 minutes. Auto-verdicts choose
// the expected side on calibration trials (an attentive subject) and a
// seeded coin on primary trials. Turbo runs are labeled in the log and are
// NEVER confirmatory data.
// ---------------------------------------------------------------------------

#include <atomic>
#include <cmath>
#include <fstream>
#include <random>
#include <string>
#include <thread>
#include <vector>

#include "raylib.h"

#include "json.hpp"
#include "common/debug_log.hpp"
#include "common/det_rng.hpp"
#include "common/jsonl_logger.hpp"
#include "common/sha256.hpp"
#include "common/timeline.hpp"
#include "q1_session/session_plan.hpp"
#include "q1_session/ui_common.hpp"

struct SessionArgs {
    std::string stimset_root;  // dir containing manifest.json + variant dirs
    std::string subject = "sub-00";
    std::string session = "ses-00";
    unsigned seed = 0;         // 0 -> drawn from random_device (and logged)
    bool turbo = false;        // selftest pacing + auto-verdicts
    bool skip_verify = false;  // dev only: skip the stimulus hash check
};

// verify_stimuli() — recompute every variant's sequence hash from the frame
// files on disk and compare with the manifest. Both sessions must run on
// byte-identical stimuli (design v4 §2); any mismatch refuses the session.
// FULL verification (every frame of every variant), parallelized across
// worker threads — safety kept, startup time cut ~5-8x.
inline bool verify_stimuli(const std::string& root, const nlohmann::json& m) {
    struct Item { std::string id, expect, got; };
    std::vector<Item> items;
    for (auto it = m["artifacts"].begin(); it != m["artifacts"].end(); ++it)
        items.push_back({it.key(), it.value()["sequence_sha256"].get<std::string>(), ""});

    std::atomic<size_t> next{0};
    auto worker = [&] {
        for (;;) {
            const size_t k = next.fetch_add(1);
            if (k >= items.size()) return;
            Sha256 seq;
            for (int f = 0; f < TL_TOTAL; ++f) {
                char name[32];
                std::snprintf(name, sizeof(name), "frame_%04d.png", f);
                const std::string fh = sha256_file_hex(root + "/" + items[k].id + "/" + name);
                if (fh.empty()) { items[k].got = "MISSING_FRAME"; return; }
                seq.update(fh.data(), fh.size());
            }
            items[k].got = seq.hex_digest();
        }
    };
    const unsigned n_threads = std::min(8u, std::max(2u, std::thread::hardware_concurrency()));
    std::vector<std::thread> pool;
    for (unsigned t = 0; t < n_threads; ++t) pool.emplace_back(worker);
    for (auto& t : pool) t.join();  // DebugLog is not thread-safe: log only after join

    for (const auto& it : items)
        if (it.got != it.expect) {
            DebugLog::error("HASH MISMATCH on " + it.id + " — stimuli are not the frozen set");
            return false;
        }
    DebugLog::info("stimulus verification PASSED (" + std::to_string(items.size()) +
                   " variants, " + std::to_string(n_threads) + " threads)");
    return true;
}

// run_full_session() — returns process exit code (0 = completed + valid).
inline int run_full_session(const SessionArgs& a) {
    const std::string base =
        "D:/personal project/NEXA-4/only_for_testing/future_testing";

    // ---- manifest ----
    nlohmann::json manifest;
    {
        std::ifstream mf(a.stimset_root + "/manifest.json");
        if (!mf) { std::fprintf(stderr, "no manifest.json in %s\n", a.stimset_root.c_str()); return 2; }
        try { mf >> manifest; } catch (...) { std::fprintf(stderr, "manifest parse error\n"); return 2; }
    }

    // ---- log locations (BIDS-flavored, design v4 file layout) ----
    const std::string beh_dir = base + "/logs/study-q1/" + a.subject + "/" + a.session + "/beh";
    std::error_code ec;
    std::filesystem::create_directories(beh_dir, ec);
    if (ec) { std::fprintf(stderr, "cannot create %s\n", beh_dir.c_str()); return 2; }
    DebugLog::open(beh_dir + "/debug_" + utc_run_stamp() + ".log",
                   "q1_session 0.7.1 FULL SESSION " + a.subject + " " + a.session +
                       (a.turbo ? " [TURBO — never confirmatory]" : ""));

    // ---- master seed (logged; the plan is fully derived from it) ----
    unsigned seed = a.seed;
    if (seed == 0) { std::random_device rd; seed = rd(); }
    DebugLog::info("master seed = " + std::to_string(seed));

    // ---- stimulus verification ----
    if (!a.skip_verify) {
        DebugLog::info("verifying stimuli against manifest hashes…");
        if (!verify_stimuli(a.stimset_root, manifest)) return 2;
    } else {
        DebugLog::warn("stimulus verification SKIPPED (--skip-verify, dev only)");
    }

    // ---- session plan ----
    SessionPlan plan = build_session_plan(manifest, seed);
    std::string perr;
    if (!plan.ok || !verify_plan(plan, perr)) {
        DebugLog::error("plan invalid: " + (plan.ok ? perr : plan.error));
        return 2;
    }
    DebugLog::info("plan verified: 30 preview, 5 practice, 30 keep/reject, 146 pairwise, break after " +
                   std::to_string(plan.break_after));

    JsonlLogger log(beh_dir + "/" + a.subject + "_" + a.session + "_task-q1_run-01_events.jsonl",
                    a.subject, a.session);
    if (!log.ok()) { DebugLog::error("cannot open events JSONL"); return 2; }

    const int W = 1280, H = 720;
    SetTraceLogCallback(raylib_trace_to_debug);
    // raylib caches the working directory AT InitWindow and prepends it to
    // screenshot paths — chdir must happen BEFORE window creation.
    std::filesystem::current_path(beh_dir, ec);
    InitWindow(W, H, "q1_session — session");
    SetTargetFPS(60);

    log.log("session_start",
            {{"task", "q1"},
             {"schema", "nexa.q1.v4"},
             {"app_name", "q1_session"},
             {"app_version", "0.7.1"},
             {"subject_role", a.turbo ? "pilot" : "unspecified-set-at-freeze"},
             {"mode", "full_session"},
             {"ui_mode", "confirm"},
             {"turbo", a.turbo},
             {"stimset_id", manifest.value("stimset_id", "?")},
             {"stimset_content_sha256", manifest.value("content_sha256", "?")},
             {"rng", {{"engine", "std::mt19937"}, {"seed", seed},
                      {"protocol", "session_plan_v1: preview shuffle, keep_reject shuffle, "
                                   "practice picks, main shuffle(128), repeat insertions "
                                   "(det_rng draws in fixed order)"}}},
             {"planned_order", plan_json(plan)},
             {"fps_logical", TL_FPS},
             {"n_frames", TL_TOTAL},
             {"display", {{"w_px", GetScreenWidth()}, {"h_px", GetScreenHeight()},
                          {"refresh_hz", GetMonitorRefreshRate(GetCurrentMonitor())}}}});

    // ---- shared playback state ----
    enum class Phase { PREVIEW, PRACTICE, KEEPREJECT, PAIRWISE, BREAK, DONE };
    Phase phase = Phase::PREVIEW;
    int item = 0;              // index within the current phase
    FrameSeq seqL, seqR;
    double playhead = TL_SCN0; // preview/keep-reject play the scenario only
    bool playing = true;
    int loops = 0;
    double trial_start_ms = log.elapsed_ms();
    long long sync_violations = 0;
    int cal_pass = 0, cal_total = 0;
    int kr_done = 0, pw_done = 0, pr_done = 0;
    bool break_taken = false, shot_taken = false;
    const double rate = a.turbo ? 30.0 : 1.0;
    std::mt19937 auto_rng(seed ^ 0xA5A5A5A5u);  // selftest auto-verdict coin

    const Rectangle paneL = {30, 84, W / 2.0f - 45, H - 194.0f};
    const Rectangle paneR = {W / 2.0f + 15, 84, W / 2.0f - 45, H - 194.0f};
    const Rectangle paneC = {W / 2.0f - 250, 84, 500, H - 194.0f};  // single-pane phases
    const Rectangle bar = {30, H - 100.0f, W - 60.0f, 22};

    auto dir_of = [&](const std::string& id) { return a.stimset_root + "/" + id; };

    // ---- preview grid (fast: two pages of static post-tap snapshots) ----
    // The preview exists so every variant has been SEEN once before any
    // verdict (equalized exposure, scale-setting). A paged grid does that in
    // ~20-30 s instead of a 3-minute reel. Snapshot = frame 168 (post-tap):
    // the most consequence-revealing single moment.
    constexpr int PREVIEW_PER_PAGE = 15;
    const int preview_pages =
        (int(plan.preview.size()) + PREVIEW_PER_PAGE - 1) / PREVIEW_PER_PAGE;
    int preview_page = 0;
    double page_start_ms = log.elapsed_ms();
    const double page_dwell_ms = a.turbo ? 300.0 : 8000.0;  // minimum look time
    std::vector<Texture2D> thumbs;
    auto load_thumbs = [&] {
        for (const auto& id : plan.preview) {
            Image im = LoadImage((dir_of(id) + "/frame_0168.png").c_str());
            thumbs.push_back(im.data ? LoadTextureFromImage(im) : Texture2D{});
            if (im.data) UnloadImage(im);
        }
    };
    auto unload_thumbs = [&] {
        for (auto& t : thumbs)
            if (t.id) UnloadTexture(t);
        thumbs.clear();
    };

    auto log_playback = [&](const char* action, double before, double after) {
        log.log("playback_event",
                {{"phase", phase == Phase::PRACTICE ? "practice" : "main"},
                 {"action", action},
                 {"playhead_frame_before", int(before)},
                 {"playhead_frame_after", int(after)},
                 {"loop_count", loops}});
    };

    // start_item() — load the current phase's stimulus/stimuli, reset the
    // playback clock, and log stimulus_shown. (Preview is a grid, not items.)
    auto start_item = [&] {
        loops = 0;
        playing = true;
        trial_start_ms = log.elapsed_ms();
        if (phase == Phase::KEEPREJECT) {
            seqL.load_dir(dir_of(plan.keep_reject[size_t(item)]));
            seqL.invalidate();
            playhead = TL_SCN0;
            log.log("stimulus_shown",
                    {{"trial_index", item}, {"trial_type", "keep_reject"}, {"phase", "main"},
                     {"stims", nlohmann::ordered_json::array(
                                   {{{"stim_id", plan.keep_reject[size_t(item)]}, {"pos", "center"}}})},
                     {"sync", false}});
        } else {  // PRACTICE / PAIRWISE
            const PlanTrial& t = (phase == Phase::PRACTICE) ? plan.practice[size_t(item)]
                                                            : plan.pairwise[size_t(item)];
            seqL.load_dir(dir_of(t.left));
            seqR.load_dir(dir_of(t.right));
            seqL.invalidate();
            seqR.invalidate();
            playhead = 0;  // pairwise trials include the inspection orbit
            log.log("stimulus_shown",
                    {{"trial_index", item},
                     {"trial_type", t.type},
                     {"phase", phase == Phase::PRACTICE ? "practice" : "main"},
                     {"pair_index", t.pair_index},
                     {"stratum", t.stratum.empty() ? nlohmann::ordered_json(nullptr)
                                                   : nlohmann::ordered_json(t.stratum)},
                     {"is_repeat_pair", t.is_repeat},
                     {"stims", nlohmann::ordered_json::array(
                                   {{{"stim_id", t.left}, {"pos", "left"}},
                                    {{"stim_id", t.right}, {"pos", "right"}}})},
                     {"sync", true}});
        }
        DebugLog::info(std::string("phase ") + std::to_string(int(phase)) + " item " +
                       std::to_string(item + 1));
    };

    // advance_phase() — move to the next block in the fixed session order.
    auto advance_phase = [&] {
        item = 0;
        if (phase == Phase::PREVIEW) phase = Phase::PRACTICE;
        else if (phase == Phase::PRACTICE) phase = Phase::KEEPREJECT;
        else if (phase == Phase::KEEPREJECT) phase = Phase::PAIRWISE;
        else phase = Phase::DONE;
        if (phase != Phase::DONE) start_item();
    };

    auto next_item = [&](int count) {
        ++item;
        if (item >= count) advance_phase();
        else if (phase == Phase::PAIRWISE && item == plan.break_after && !break_taken) {
            phase = Phase::BREAK;
            log.log("app_event", {{"type", "break_start"}, {"after_trial", item}});
        } else start_item();
    };

    auto give_keep_reject = [&](bool keep) {
        log.log("keep_reject_verdict",
                {{"trial_index", item}, {"trial_type", "keep_reject"}, {"phase", "main"},
                 {"stim_id", plan.keep_reject[size_t(item)]},
                 {"response", keep ? "keep" : "reject"}, {"response_int", keep ? 1 : 0},
                 {"rt_ms", log.elapsed_ms() - trial_start_ms},
                 {"frame_at_verdict", int(playhead)}, {"loops_watched", loops},
                 {"ended_on", "response"},
                 {"input", {{"device", a.turbo ? "turbo_auto" : "keyboard"}}}});
        ++kr_done;
        next_item(int(plan.keep_reject.size()));
    };

    auto give_pairwise = [&](bool left) {
        const bool practice = phase == Phase::PRACTICE;
        const PlanTrial& t = practice ? plan.practice[size_t(item)] : plan.pairwise[size_t(item)];
        nlohmann::ordered_json j{
            {"trial_index", item},
            {"trial_type", t.type},
            {"phase", practice ? "practice" : "main"},
            {"pair_index", t.pair_index},
            {"stim_a", t.left}, {"stim_b", t.right},
            {"pos_a", "left"}, {"pos_b", "right"},
            {"choice_side", left ? "left" : "right"},
            {"winner", left ? t.left : t.right}, {"loser", left ? t.right : t.left},
            {"tie", false},
            {"rt_ms", log.elapsed_ms() - trial_start_ms},
            {"frame_at_verdict", int(playhead)},
            {"loops_watched", loops},
            {"stratum", t.stratum.empty() ? nlohmann::ordered_json(nullptr)
                                          : nlohmann::ordered_json(t.stratum)},
            {"s_score", t.pair_index >= 0 ? nlohmann::ordered_json(t.s_score)
                                          : nlohmann::ordered_json(nullptr)},
            {"is_repeat_pair", t.is_repeat},
            {"ended_on", "response"},
            {"input", {{"device", a.turbo ? "turbo_auto" : "keyboard"}}}};
        if (t.type == "calibration") {
            const bool passed = (left ? "left" : "right") == t.cal_expected;
            j["passed"] = passed;
            ++cal_total;
            if (passed) ++cal_pass;
        }
        log.log("pairwise_verdict", j);
        if (practice) { ++pr_done; next_item(int(plan.practice.size())); }
        else { ++pw_done; next_item(int(plan.pairwise.size())); }
    };

    // session starts on the preview grid
    load_thumbs();
    log.log("app_event", {{"type", "preview_start"}, {"pages", preview_pages},
                          {"per_page", PREVIEW_PER_PAGE}});

    while (!WindowShouldClose() && phase != Phase::DONE) {
        const double in_trial = log.elapsed_ms() - trial_start_ms;
        const bool pair_phase = phase == Phase::PRACTICE || phase == Phase::PAIRWISE;
        const bool unlocked = !pair_phase || loops >= 1;  // mandatory full first playback

        // ---- preview grid: glance at every variant, page through, done ----
        if (phase == Phase::PREVIEW) {
            const bool dwell_ok = log.elapsed_ms() - page_start_ms > page_dwell_ms;
            if (a.turbo && !shot_taken && preview_page == 0 && dwell_ok) {
                TakeScreenshot("preview_grid_screenshot.png");
                shot_taken = true;  // reused: one screenshot per selftest run
            }
            if (dwell_ok && (a.turbo || IsKeyPressed(KEY_SPACE))) {
                log.log("app_event", {{"type", "preview_page_done"}, {"page", preview_page},
                                      {"dwell_ms", log.elapsed_ms() - page_start_ms}});
                ++preview_page;
                page_start_ms = log.elapsed_ms();
                if (preview_page >= preview_pages) {
                    unload_thumbs();
                    advance_phase();  // -> PRACTICE (start_item inside)
                    continue;
                }
            }
            BeginDrawing();
            ClearBackground({24, 24, 24, 255});
            DrawText(TextFormat("These are all the stands (%d/%d) - just look, nothing to answer",
                                preview_page + 1, preview_pages),
                     30, 18, 20, RAYWHITE);
            if (dwell_ok)
                DrawText(preview_page + 1 < preview_pages ? "Press SPACE for the next page"
                                                          : "Press SPACE to begin",
                         30, 48, 18, Color{240, 200, 90, 255});
            const float tw = 169, th = 190, gap = 12;
            const float x0 = (W - (5 * tw + 4 * gap)) / 2.0f, y0 = 92;
            for (int k = 0; k < PREVIEW_PER_PAGE; ++k) {
                const int idx = preview_page * PREVIEW_PER_PAGE + k;
                if (idx >= int(thumbs.size())) break;
                const Rectangle cell = {x0 + (k % 5) * (tw + gap), y0 + (k / 5) * (th + gap),
                                        tw, th};
                if (thumbs[size_t(idx)].id)
                    DrawTexturePro(thumbs[size_t(idx)],
                                   {0, 0, float(thumbs[size_t(idx)].width),
                                    float(thumbs[size_t(idx)].height)},
                                   cell, {0, 0}, 0, WHITE);
                DrawRectangleLinesEx(cell, 1, Color{90, 90, 96, 255});
            }
            EndDrawing();
            continue;
        }

        // ---- input / turbo script ----
        if (phase == Phase::BREAK) {
            if ((a.turbo && in_trial > 500) || IsKeyPressed(KEY_SPACE)) {
                log.log("app_event", {{"type", "break_end"}});
                break_taken = true;
                phase = Phase::PAIRWISE;
                start_item();
            }
        } else if (a.turbo) {
            if (phase == Phase::KEEPREJECT && in_trial > 250)
                give_keep_reject(det_bounded(auto_rng, 2) == 0);
            else if (pair_phase && unlocked && in_trial > 150) {
                const PlanTrial& t = phase == Phase::PRACTICE ? plan.practice[size_t(item)]
                                                              : plan.pairwise[size_t(item)];
                if (t.type == "calibration") give_pairwise(t.cal_expected == "left");
                else give_pairwise(det_bounded(auto_rng, 2) == 0);
            }
            if (!shot_taken && phase == Phase::PAIRWISE && item == 10) {
                TakeScreenshot("session_selftest_screenshot.png");
                shot_taken = true;
            }
        } else {
            if (phase == Phase::KEEPREJECT) {
                if (IsKeyPressed(KEY_F)) give_keep_reject(true);
                else if (IsKeyPressed(KEY_J)) give_keep_reject(false);
            } else if (pair_phase && unlocked) {
                if (IsKeyPressed(KEY_A)) give_pairwise(true);
                else if (IsKeyPressed(KEY_L)) give_pairwise(false);
            }
            if (pair_phase && unlocked) {
                if (IsKeyPressed(KEY_SPACE)) {
                    playing = !playing;
                    log_playback(playing ? "play" : "pause", playhead, playhead);
                }
                if (IsKeyPressed(KEY_R)) {
                    double b = playhead;
                    playhead = TL_SCN0;
                    playing = true;
                    log_playback("replay", b, playhead);
                }
            }
        }
        if (phase == Phase::DONE || phase == Phase::BREAK) {
            if (phase == Phase::BREAK) {  // draw the break screen
                BeginDrawing();
                ClearBackground({24, 24, 24, 255});
                const char* msg = "Break — press SPACE when ready to continue";
                DrawText(msg, (W - MeasureText(msg, 26)) / 2, H / 2 - 13, 26, RAYWHITE);
                EndDrawing();
            }
            continue;
        }

        // ---- advance the shared playhead ----
        if (playing) {
            playhead += GetFrameTime() * TL_FPS * rate;
            if (playhead >= TL_TOTAL) {
                playhead = TL_SCN0 + std::fmod(playhead - TL_TOTAL, double(TL_TOTAL - TL_SCN0));
                ++loops;
                log_playback("loop", TL_TOTAL - 1, playhead);
            }
        }
        const int frame = int(playhead);

        // ---- draw ----
        BeginDrawing();
        ClearBackground({24, 24, 24, 255});
        const char* status = scenario_status(frame);
        if (phase == Phase::KEEPREJECT) {
            DrawText("Would you keep this stand for your phone?   [F] keep    [J] reject",
                     30, 18, 20, RAYWHITE);
        } else {
            DrawText("Which would you choose for your phone in this scenario?", 30, 18, 20, RAYWHITE);
            if (!unlocked)
                DrawText("Watch the complete playback first.", W - 330, 22, 16,
                         Color{240, 200, 90, 255});
            else
                DrawText("[A] choose left     [L] choose right", W - 330, 22, 16, GRAY);
        }
        DrawText(status, (W - MeasureText(status, 22)) / 2, 52, 22, Color{220, 220, 225, 255});

        if (pair_phase) {
            DrawRectangleLinesEx(paneL, 2, LIGHTGRAY);
            DrawRectangleLinesEx(paneR, 2, LIGHTGRAY);
            DrawText("A", int(paneL.x + 10), int(paneL.y + 8), 28, RAYWHITE);
            DrawText("B", int(paneR.x + 10), int(paneR.y + 8), 28, RAYWHITE);
            const bool okL = seqL.ensure(frame), okR = seqR.ensure(frame);
            if (!okL || !okR) DebugLog::error("frame decode failed at " + std::to_string(frame));
            if (seqL.loaded != seqR.loaded) ++sync_violations;
            draw_seq_pane(paneL, seqL.tex);
            draw_seq_pane(paneR, seqR.tex);
        } else {
            DrawRectangleLinesEx(paneC, 2, LIGHTGRAY);
            seqL.ensure(frame);
            draw_seq_pane(paneC, seqL.tex);
        }

        // plain progress bar, unlabeled dots (confirmatory surface, SD-15)
        DrawRectangleRec(bar, {60, 60, 60, 255});
        const float u = float(playhead) / (TL_TOTAL - 1);
        DrawRectangleRec({bar.x, bar.y, bar.width * u, bar.height}, {120, 160, 220, 255});
        for (const auto& mk : TL_MARKS)
            DrawCircle(int(bar.x + bar.width * mk.frame / float(TL_TOTAL - 1)),
                       int(bar.y + bar.height / 2), 3, Color{150, 150, 155, 255});
        DrawRectangleRec({bar.x + bar.width * u - 3, bar.y - 4, 6, bar.height + 8}, RAYWHITE);

        if (pair_phase && unlocked) {
            const float bw = 220.0f, bh = 26.0f, by = H - 40.0f;
            float bx = (W - 2 * bw - 6) / 2.0f;
            if (ui_button({bx, by, bw, bh}, playing ? "Pause  (SPACE)" : "Play  (SPACE)")) {
                playing = !playing;
                log_playback(playing ? "play" : "pause", playhead, playhead);
            }
            if (ui_button({bx + bw + 6, by, bw, bh}, "Replay  (R)")) {
                double b = playhead;
                playhead = TL_SCN0;
                playing = true;
                log_playback("replay", b, playhead);
            }
        }
        EndDrawing();
    }

    const bool completed = phase == Phase::DONE;
    const bool gate_pass = cal_total == 8 && cal_pass >= 7;
    const bool sync_ok = sync_violations == 0;
    DebugLog::write(gate_pass ? "INFO" : "ERROR",
                    std::string(gate_pass ? "PASS" : "FAIL") + ": calibration gate " +
                        std::to_string(cal_pass) + "/" + std::to_string(cal_total) + " (need >=7/8)");
    DebugLog::write(sync_ok ? "INFO" : "ERROR",
                    std::string(sync_ok ? "PASS" : "FAIL") + ": sync violations = " +
                        std::to_string(sync_violations));
    log.log("session_end",
            {{"completed", completed},
             {"abort_reason", completed ? nlohmann::ordered_json(nullptr)
                                        : nlohmann::ordered_json("window_closed")},
             {"n_practice_completed", pr_done},
             {"n_keep_reject_completed", kr_done},
             {"n_pairwise_completed", pw_done},
             {"validity",
              {{"calibration_gate", gate_pass ? "pass" : "FAIL"},
               {"calibration_passed", cal_pass}, {"calibration_total", cal_total},
               {"sync_violations", sync_violations},
               {"replay_check", "planned_order logged; seed+protocol re-derivable"},
               {"completed", completed}}},
             {"duration_s", log.elapsed_ms() / 1000.0}});
    seqL.unload();
    seqR.unload();
    CloseWindow();
    const int rc = (completed && gate_pass && sync_ok) ? 0 : 1;
    DebugLog::info("session end: exit code " + std::to_string(rc));
    return rc;
}
