// q1_session — FRAME PLAYER with separated UI modes (Stage B.1, SD-15)
//
// Stimulus sources:
//   default          : procedural placeholder cartoon (DEV ONLY — hard-guarded
//                      out of confirmatory mode: its colors encode class)
//   --frames A B     : frozen 4D artifacts played side by side from ONE
//                      shared frame index (the real presentation path)
//
// UI modes (the core Stage B.1 change — the debug instrument must not
// silently become the scientific instrument):
//   --mode inspect (default) : developer/pilot tools — pause/stop/replay,
//        frame stepping, slow motion, event jumps, scrub, labeled markers.
//   --mode confirm           : confirmatory presentation — mandatory complete
//        first playback at 1x; then ONLY Pause/Play and Replay (and the
//        synchronized "Inspect shape" orbit if --orbit ondemand). No frame
//        stepping, no slow motion, no event jumps, no scrub, no technical
//        labels. Timeline shows unlabeled dots. Live status line says WHAT
//        happens ("Screen tapped"), never what it MEANS (no stability/
//        quality/class words). Requires --frames.
//
// Orbit handling (artifacts start with a controlled 360° geometry orbit):
//   --orbit auto     : first playback includes the orbit; loops replay the
//                      scenario only (orbit once).
//   --orbit ondemand : playback starts at the scenario; "Inspect shape" (I)
//                      plays the synchronized orbit for BOTH panes and
//                      returns exactly to where the viewer was. Logged.
//
// --blind : randomly swaps which artifact is on which side (seed logged, not
//           echoed to console) — for the human perceptibility pilot.
//
// Modes:
//   q1_session.exe [--frames A B] [--mode inspect|confirm] [--orbit auto|ondemand] [--blind]
//   add --selftest for the scripted test run (exit 0 = all checks pass)

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <random>
#include <string>
#include <vector>

#include "raylib.h"
#include "rlgl.h"

#include "json.hpp"
#include "common/debug_log.hpp"
#include "common/jsonl_logger.hpp"
#include "common/phone.hpp"
#include "common/presentation.hpp"
#include "common/stl_read.hpp"
#include "common/timeline.hpp"

using nlohmann::ordered_json;
namespace fs = std::filesystem;

// raylib_trace_to_debug() — raylib's internal messages -> DebugLog file.
// Installed BEFORE InitWindow() so init messages are captured too.
static void raylib_trace_to_debug(int logLevel, const char* text, va_list args) {
    char buf[1024];
    std::vsnprintf(buf, sizeof(buf), text, args);
    const char* lvl = (logLevel >= 5) ? "ERROR" : (logLevel == 4) ? "WARN" : "INFO";
    DebugLog::write(std::string("RAYLIB-") + lvl, buf);
}

// ------------------------------------------------------- cartoon (dev only) --
// Procedural placeholder panes. DEV/INSPECT ONLY: its per-variant colors are
// exactly the kind of preference cue SD-15 bans from real experiments.
struct Stim {
    const char* id;
    float tilt_deg, base_w, lip_h, wobble_deg, wobble_decay;
    Color body;
};

// impulse_wobble() — damped 3 Hz rocking sine started at an event frame.
static float impulse_wobble(int s, int impulse_frame, const Stim& st) {
    if (s < impulse_frame) return 0.0f;
    float t = (s - impulse_frame) / static_cast<float>(TL_FPS);
    return st.wobble_deg * std::sin(2.0f * PI * 3.0f * t) * std::exp(-st.wobble_decay * t);
}

// draw_stim_frame() — cartoon pane: pure function of (stim, scenario frame).
static void draw_stim_frame(Rectangle pane, const Stim& st, int s) {
    const float cx     = pane.x + pane.width * 0.5f;
    const float ground = pane.y + pane.height * 0.86f;

    float shake = 0.0f;
    if (s >= SC_DISTURB && s < SC_DISTURB + 12)
        shake = 4.0f * std::sin((s - SC_DISTURB) * 1.9f) * (1.0f - (s - SC_DISTURB) / 12.0f);

    DrawLineEx({pane.x + 8, ground}, {pane.x + pane.width - 8, ground}, 2.0f, GRAY);

    float wob = impulse_wobble(s, SC_INSERT, st) * 0.7f + impulse_wobble(s, SC_TAP, st) +
                impulse_wobble(s, SC_DISTURB, st) * 1.4f;

    const float pivot_x = cx + shake, pivot_y = ground;
    rlPushMatrix();
    rlTranslatef(pivot_x, pivot_y, 0);
    rlRotatef(wob, 0, 0, 1);
    rlTranslatef(-pivot_x, -pivot_y, 0);

    const float base_h = 12.0f;
    DrawRectangleRec({pivot_x - st.base_w * 0.5f, ground - base_h, st.base_w, base_h}, st.body);
    const float sup_len = pane.height * 0.42f;
    Vector2 sup_root = {pivot_x + st.base_w * 0.18f, ground - base_h};
    float a = (90.0f - st.tilt_deg) * DEG2RAD;
    Vector2 sup_tip = {sup_root.x - sup_len * std::cos(a) * 0.35f, sup_root.y - sup_len * std::sin(a)};
    DrawLineEx(sup_root, sup_tip, 10.0f, st.body);
    DrawRectangleRec({pivot_x - st.base_w * 0.5f, ground - base_h - st.lip_h, 8.0f, st.lip_h}, st.body);

    const float ph_w = 16.0f, ph_len = pane.height * 0.34f;
    float seat_x = pivot_x - st.base_w * 0.5f + 8.0f + ph_w * 0.5f + 2.0f;
    float seat_y = ground - base_h;
    float phone_angle = st.tilt_deg;
    Vector2 ph_base;
    bool visible = true;
    if (s < SC_INSERT) {
        float u = s / static_cast<float>(SC_INSERT);
        ph_base = {seat_x + 60.0f * (1.0f - u), seat_y - 140.0f * (1.0f - u)};
        phone_angle = st.tilt_deg * u;
    } else if (s < SC_SEATED) {
        float u = (s - SC_INSERT) / static_cast<float>(SC_SEATED - SC_INSERT);
        ph_base = {seat_x + 6.0f * (1.0f - u), seat_y};
    } else if (s < SC_REMOVE) {
        ph_base = {seat_x, seat_y};
    } else {
        float u = (s - SC_REMOVE) / static_cast<float>(SC_LEN - SC_REMOVE);
        ph_base = {seat_x + 40.0f * u, seat_y - 160.0f * u};
        visible = u < 0.95f;
    }
    if (visible) {
        rlPushMatrix();
        rlTranslatef(ph_base.x, ph_base.y, 0);
        rlRotatef(-phone_angle, 0, 0, 1);
        DrawRectangleRounded({-ph_w * 0.5f, -ph_len, ph_w, ph_len}, 0.4f, 6, DARKBLUE);
        rlPopMatrix();
    }
    if (s >= SC_TAP - 4 && s < SC_TAP + 8)
        DrawCircle(static_cast<int>(seat_x + 24), static_cast<int>(seat_y - ph_len * 0.9f), 7, RED);
    rlPopMatrix();
}

// -------------------------------------------------------------- frame seq --
// FrameSeq — streaming player for one frozen PNG sequence: decodes a frame
// only when the index changes; texture reused via UpdateTexture.
struct FrameSeq {
    std::vector<std::string> files;
    Texture2D tex{};
    int loaded = -1;

    bool load_dir(const std::string& dir) {
        std::error_code ec;
        for (const auto& e : fs::directory_iterator(dir, ec)) {
            const std::string n = e.path().filename().string();
            if (n.rfind("frame_", 0) == 0 && e.path().extension() == ".png")
                files.push_back(e.path().string());
        }
        std::sort(files.begin(), files.end());
        return !files.empty();
    }
    bool ensure(int idx) {
        if (idx == loaded) return true;
        Image im = LoadImage(files[static_cast<size_t>(idx)].c_str());
        if (im.data == nullptr) return false;
        if (tex.id == 0) tex = LoadTextureFromImage(im);
        else UpdateTexture(tex, im.data);
        UnloadImage(im);
        loaded = idx;
        return true;
    }
    void unload() { if (tex.id) UnloadTexture(tex); }
};

// ui_button() — minimal immediate-mode button; true on click.
static bool ui_button(Rectangle r, const char* label) {
    const Vector2 m = GetMousePosition();
    const bool hover = CheckCollisionPointRec(m, r);
    DrawRectangleRec(r, hover ? Color{80, 80, 92, 255} : Color{55, 55, 62, 255});
    DrawRectangleLinesEx(r, 1, Color{120, 120, 130, 255});
    const int tw = MeasureText(label, 14);
    DrawText(label, int(r.x + (r.width - tw) / 2), int(r.y + (r.height - 14) / 2), 14, RAYWHITE);
    return hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

// draw_seq_pane() — current frame fitted into a pane (aspect kept; NO
// per-variant zoom — both panes use the identical mapping). flip_y is used
// for render-texture sources (stored upside down).
static void draw_seq_pane(const Rectangle& pane, const Texture2D& tex, bool flip_y = false) {
    const float sx = (pane.width - 8) / tex.width, sy = (pane.height - 8) / tex.height;
    const float s = std::min(sx, sy);
    const float w = tex.width * s, h = tex.height * s;
    const Rectangle dst = {pane.x + (pane.width - w) / 2, pane.y + (pane.height - h) / 2, w, h};
    DrawTexturePro(tex, {0, 0, float(tex.width), flip_y ? -float(tex.height) : float(tex.height)},
                   dst, {0, 0}, 0, WHITE);
}

// FreeView — inspect/engineer-mode live 3D viewer: rotate/tilt to ANY angle,
// wheel to zoom, around the FULL SCENE of the paused moment — stand, phone,
// rock angle, fingertip — reconstructed from the artifact's poses.json (the
// same pose_at_frame output the offline renderer consumed). The SAME camera
// pose is applied to BOTH panes so A/B stay comparable; per-pane target =
// that solid's own center. SD-15: absent from confirmatory/production mode.
struct PoseRec {
    float rock = 0, shake = 0, px = 0, py = 0, pz = 0, recline = 0;
    bool on_stand = true, visible = true, fvis = false;
    float fx = 0, fy = 0, fz = 0;
};

struct FreeView {
    bool available = false;
    bool scene_ok = false;  // poses.json loaded -> full-scene reconstruction
    Model stand_a{}, stand_b{};
    Vector3 target_a{}, target_b{};
    std::vector<PoseRec> poses_a, poses_b;
    float base_d_a = 85.0f, base_d_b = 85.0f;
    Model phone{}, table{}, fing_cyl{}, fing_tip{};
    float az = 38.0f, el = 18.0f, dist = 450.0f, dist0 = 450.0f;
    RenderTexture2D rt_a{}, rt_b{};
    Shader shader{};

    // load_poses() — read one variant's per-frame scene state.
    static bool load_poses(const std::string& dir, std::vector<PoseRec>& out, float& base_d) {
        std::ifstream f(dir + "/poses.json");
        if (!f) return false;
        nlohmann::json j;
        try { f >> j; } catch (...) { return false; }
        base_d = j.value("base_d", 85.0f);
        for (const auto& p : j["poses"]) {
            PoseRec r;
            r.rock = p.value("rock", 0.0f);   r.shake = p.value("shake", 0.0f);
            r.px = p.value("px", 0.0f);       r.py = p.value("py", 0.0f);
            r.pz = p.value("pz", 0.0f);       r.recline = p.value("recline", 0.0f);
            r.on_stand = p.value("on_stand", true);
            r.visible = p.value("visible", true);
            r.fvis = p.value("fvis", false);
            r.fx = p.value("fx", 0.0f); r.fy = p.value("fy", 0.0f); r.fz = p.value("fz", 0.0f);
            out.push_back(r);
        }
        return !out.empty();
    }

    // init() — STL solids + poses + shared props/shader/starting pose.
    void init(const std::string& dir_a, const std::string& dir_b) {
        namespace fs = std::filesystem;
        const std::string stl_a = (fs::path(dir_a).parent_path() /
                                   (fs::path(dir_a).filename().string() + ".stl")).string();
        const std::string stl_b = (fs::path(dir_b).parent_path() /
                                   (fs::path(dir_b).filename().string() + ".stl")).string();
        Mesh ma = read_binary_stl(stl_a), mb = read_binary_stl(stl_b);
        if (ma.vertexCount == 0 || mb.vertexCount == 0) {
            DebugLog::warn("free view unavailable (STL missing/unreadable): " + stl_a);
            return;
        }
        stand_a = LoadModelFromMesh(ma);
        stand_b = LoadModelFromMesh(mb);
        scene_ok = load_poses(dir_a, poses_a, base_d_a) && load_poses(dir_b, poses_b, base_d_b);
        if (!scene_ok)
            DebugLog::warn("poses.json missing/unreadable — free view falls back to bare solids");
        shader = load_plain_shader();
        phone = LoadModelFromMesh(GenMeshCube(float(PHONE_W), float(PHONE_T), float(PHONE_L)));
        table = LoadModelFromMesh(GenMeshCube(460, 420, 3));
        fing_cyl = LoadModelFromMesh(GenMeshCylinder(6.5f, 34.0f, 16));
        fing_tip = LoadModelFromMesh(GenMeshSphere(6.5f, 12, 12));
        for (Model* m : {&stand_a, &stand_b, &phone, &table, &fing_cyl, &fing_tip})
            m->materials[0].shader = shader;
        const BoundingBox ba = GetMeshBoundingBox(ma), bb = GetMeshBoundingBox(mb);
        target_a = Vector3Scale(Vector3Add(ba.min, ba.max), 0.5f);
        target_b = Vector3Scale(Vector3Add(bb.min, bb.max), 0.5f);
        const float da = Vector3Length(Vector3Subtract(ba.max, ba.min));
        const float db = Vector3Length(Vector3Subtract(bb.max, bb.min));
        dist0 = dist = std::max(280.0f, std::max(da, db) * 1.9f);
        rt_a = LoadRenderTexture(ART_W, ART_H);
        rt_b = LoadRenderTexture(ART_W, ART_H);
        available = true;
        DebugLog::info(std::string("free view ready (STL solids loaded, ") +
                       (scene_ok ? "full-scene poses OK)" : "bare-solid fallback)"));
    }

    Camera3D camera(const Vector3& target) const {
        const float azr = az * DEG2RAD, elr = el * DEG2RAD;
        Camera3D cam{};
        cam.target = target;
        cam.position = {target.x + dist * std::cos(elr) * std::sin(azr),
                        target.y - dist * std::cos(elr) * std::cos(azr),
                        target.z + dist * std::sin(elr)};
        cam.up = {0, 0, 1};
        cam.fovy = 40.0f;
        cam.projection = CAMERA_PERSPECTIVE;
        return cam;
    }

    // render_pane() — the paused moment's full scene, from any angle.
    // Mirrors the offline renderer's draw layout (rock pivot at the rear
    // base edge), fed by the SAME pose numbers the artifact frames used.
    void render_pane(RenderTexture2D& rt, Model& stand, const Vector3& target,
                     const std::vector<PoseRec>& poses, float base_d, int frame) {
        BeginTextureMode(rt);
        ClearBackground(COL_BG);
        BeginMode3D(camera(target));
        if (scene_ok && !poses.empty()) {
            const PoseRec& q = poses[size_t(std::clamp(frame, 0, int(poses.size()) - 1))];
            rlPushMatrix();
            rlTranslatef(q.shake, 0, 0);
            DrawModel(table, {0, 90, -1.5f}, 1.0f, COL_TABLE);
            rlPushMatrix();
            rlTranslatef(0, base_d, 0);
            rlRotatef(q.rock, 1, 0, 0);
            rlTranslatef(0, -base_d, 0);
            DrawModel(stand, {0, 0, 0}, 1.0f, COL_STAND);
            if (q.visible && q.on_stand)
                DrawModelEx(phone, {q.px, q.py, q.pz}, {1, 0, 0}, -q.recline, {1, 1, 1}, COL_PHONE);
            rlPopMatrix();
            if (q.visible && !q.on_stand)
                DrawModelEx(phone, {q.px, q.py, q.pz}, {1, 0, 0}, -q.recline, {1, 1, 1}, COL_PHONE);
            if (q.fvis) {
                DrawModelEx(fing_cyl, {q.fx, q.fy - 34.0f, q.fz}, {1, 0, 0}, 0, {1, 1, 1}, COL_FINGER);
                DrawModel(fing_tip, {q.fx, q.fy, q.fz}, 1.0f, COL_FINGER);
            }
            rlPopMatrix();
        } else {
            DrawModel(stand, {0, 0, 0}, 1.0f, COL_STAND);  // fallback: bare solid
        }
        EndMode3D();
        EndTextureMode();
    }
};

// ------------------------------------------------------------------- main --
int main(int argc, char** argv) {
    bool selftest = false, blind = false, confirm_ui = false, orbit_ondemand = false;
    std::string frames_a, frames_b;
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--selftest") == 0) selftest = true;
        else if (std::strcmp(argv[i], "--blind") == 0) blind = true;
        // the two run profiles (one exe, pick the perspective):
        else if (std::strcmp(argv[i], "--production") == 0) confirm_ui = true;   // clean product view
        else if (std::strcmp(argv[i], "--engineer") == 0) confirm_ui = false;    // full inspection tools
        else if (std::strcmp(argv[i], "--frames") == 0) {
            if (i + 2 >= argc) { std::cerr << "--frames needs two dirs\n"; return 2; }
            frames_a = argv[++i];
            frames_b = argv[++i];
        } else if (std::strcmp(argv[i], "--mode") == 0 && i + 1 < argc) {  // legacy alias
            const std::string v = argv[++i];
            if (v == "confirm") confirm_ui = true;
            else if (v != "inspect") { std::cerr << "--mode inspect|confirm\n"; return 2; }
        } else if (std::strcmp(argv[i], "--orbit") == 0 && i + 1 < argc) {
            const std::string v = argv[++i];
            if (v == "ondemand") orbit_ondemand = true;
            else if (v != "auto") { std::cerr << "--orbit auto|ondemand\n"; return 2; }
        } else if (std::strcmp(argv[i], "--help") == 0) {
            std::cout <<
                "q1_session — Q1 stimulus player\n"
                "  --production --frames <dirA> <dirB>   clean product view: mandatory full\n"
                "                                        playback, then Pause/Replay only\n"
                "  --engineer   --frames <dirA> <dirB>   engineering view: stop/step/slow-mo/\n"
                "                                        event-jump/scrub/free-view, labels\n"
                "  options: --blind (hide+randomize sides)  --orbit auto|ondemand\n"
                "           --selftest (scripted test run)\n"
                "  keys: A/L verdict | SPACE pause | R replay | X stop | </> step | S speed\n"
                "        B/N event jump | I orbit | V free view (drag rotate, wheel zoom)\n";
            return 0;
        }
    }
    const bool frames_mode = !frames_a.empty();

    // HARD GUARD (SD-15): the procedural cartoon's colors encode behavior
    // class — it must be impossible to run it as a confirmatory stimulus.
    if (confirm_ui && !frames_mode) {
        std::cerr << "REFUSED: confirmatory mode requires --frames artifacts; "
                     "the procedural cartoon is a dev tool and encodes class by color.\n";
        return 2;
    }

    const std::string log_dir =
        "D:/personal project/NEXA-4/only_for_testing/future_testing/logs/skeleton";
    const std::string log_path = log_dir + std::string(frames_mode ? "/frames" : "/cartoon") +
                                 std::string(confirm_ui ? "_confirm" : "_inspect") +
                                 (selftest ? "_selftest_events.jsonl" : "_interactive_events.jsonl");

    std::error_code ec;
    fs::create_directories(log_dir, ec);
    if (ec) { std::cerr << "FATAL: cannot create log dir: " << ec.message() << "\n"; return 2; }
    DebugLog::open(log_dir + "/debug_q1_session_" + utc_run_stamp() + ".log",
                   std::string("q1_session 0.6.0, ui=") + (confirm_ui ? "confirm" : "inspect") +
                       ", stim=" + (frames_mode ? "frames" : "cartoon") +
                       (selftest ? ", selftest" : ", interactive") + (blind ? ", BLIND" : ""));
    DebugLog::info("events file = " + log_path);

    // --blind: coin-flip side swap; mapping goes into the JSONL only (the
    // console must not reveal which side is which to the pilot viewer).
    unsigned long long blind_seed = 0;
    bool blind_swapped = false;
    if (blind && frames_mode) {
        std::random_device rd;
        blind_seed = (static_cast<unsigned long long>(rd()) << 32) ^ rd();
        std::mt19937_64 rng(blind_seed);
        blind_swapped = (rng() & 1ull) != 0;
        if (blind_swapped) std::swap(frames_a, frames_b);
        DebugLog::info("blind mode: side assignment hidden (recorded in events JSONL)");
    } else if (frames_mode) {
        DebugLog::info("frames A = " + frames_a + " | B = " + frames_b);
    }

    std::filesystem::current_path(log_dir, ec);  // raylib screenshots land here
    if (ec) DebugLog::error("chdir to log_dir failed: " + ec.message());

    JsonlLogger log(log_path, "sub-00", selftest ? "ses-selftest" : "ses-interactive");
    if (!log.ok()) { DebugLog::error("cannot open events JSONL — exit 2"); return 2; }

    const int W = 1280, H = 720;
    SetTraceLogCallback(raylib_trace_to_debug);
    InitWindow(W, H, "q1_session");
    SetTargetFPS(60);

    FrameSeq seqA, seqB;
    int n_frames = SC_LEN;   // cartoon: scenario only, no orbit
    bool has_orbit = false;
    std::string idA = "ph-a", idB = "ph-b";
    if (frames_mode) {
        if (!seqA.load_dir(frames_a) || !seqB.load_dir(frames_b)) {
            DebugLog::error("failed to list frame PNGs — exit 2");
            CloseWindow();
            return 2;
        }
        n_frames = static_cast<int>(std::min(seqA.files.size(), seqB.files.size()));
        has_orbit = n_frames >= TL_TOTAL;
        idA = fs::path(frames_a).filename().string();
        idB = fs::path(frames_b).filename().string();
        DebugLog::info("frame player: " + std::to_string(n_frames) + " frames, orbit segment: " +
                       (has_orbit ? "yes" : "no"));
        if (n_frames != TL_TOTAL)
            DebugLog::warn("artifact length != compiled timeline (" + std::to_string(TL_TOTAL) +
                           ") — check generator/session versions match");
    }
    // where loops restart (orbit plays once) and where playback begins
    const int loop_restart = (frames_mode && has_orbit) ? TL_SCN0 : 0;
    const int start_frame  = (frames_mode && has_orbit && orbit_ondemand) ? TL_SCN0 : 0;

    const Stim stims[6] = {
        {"ph-a", 62, 150, 26, 2.0f, 6.0f, DARKGREEN}, {"ph-b", 70, 110, 18, 6.5f, 2.5f, MAROON},
        {"ph-c", 55, 170, 34, 1.2f, 8.0f, DARKPURPLE}, {"ph-d", 75, 100, 14, 9.0f, 1.8f, ORANGE},
        {"ph-e", 65, 130, 22, 4.0f, 4.0f, DARKBROWN}, {"ph-f", 58, 160, 30, 2.8f, 5.0f, DARKGRAY},
    };
    const int n_trials = frames_mode ? 1 : 3;

    ordered_json planned = ordered_json::array();
    if (frames_mode) planned.push_back({{"a", idA}, {"b", idB}});
    else
        for (int i = 0; i < n_trials; ++i)
            planned.push_back({{"a", stims[2 * i].id}, {"b", stims[2 * i + 1].id}});

    ordered_json blind_j = {{"enabled", blind}};
    if (blind && frames_mode) { blind_j["seed"] = blind_seed; blind_j["swapped"] = blind_swapped; }

    log.log("session_start",
            {{"task", "q1-skeleton"},
             {"schema", "nexa.q1.v4-skeleton"},
             {"app_name", "q1_session"},
             {"app_version", "0.6.0"},
             {"subject_role", "pilot"},
             {"mode", frames_mode ? "frame_player" : "cartoon"},
             {"ui_mode", confirm_ui ? "confirm" : "inspect"},
             {"orbit_mode", orbit_ondemand ? "ondemand" : "auto"},
             {"has_orbit", has_orbit},
             {"blind", blind_j},
             {"selftest", selftest},
             {"rng", {{"engine", "none-hardcoded-plan"}, {"seed", nullptr},
                      {"protocol", "skeleton: fixed plan, no sampling"}}},
             {"planned_order", {{"pairwise", planned}}},
             {"fps_logical", TL_FPS},
             {"n_frames", n_frames},
             {"display", {{"w_px", GetScreenWidth()}, {"h_px", GetScreenHeight()},
                          {"refresh_hz", GetMonitorRefreshRate(GetCurrentMonitor())}}}});

    const Rectangle paneL = {30, 84, W / 2.0f - 45, H - 194.0f};
    const Rectangle paneR = {W / 2.0f + 15, 84, W / 2.0f - 45, H - 194.0f};
    const Rectangle bar   = {30, H - 100.0f, W - 60.0f, 22};

    int    trial = 0;
    double playhead = start_frame;
    bool   playing = true;
    double speed = 1.0;
    int    loops = 0;
    bool   dragging = false;
    double drag_from = 0.0;
    bool   was_playing = true;
    double trial_start_ms = log.elapsed_ms();
    bool   shot_taken = false, auto_scrubbed = false;
    bool   auto_stopped = false, auto_played = false, auto_stepped = false, auto_played2 = false;
    bool   auto_blocked_tried = false;
    bool   auto_fv = false, auto_fv_shot = false, auto_fv_end = false;
    double shot_at_ms = 0;  // when the main selftest screenshot was taken
    int    blocked_attempts = 0;
    bool   orbiting = false;
    double orbit_resume = 0;
    bool   orbit_resume_playing = true;
    int    orbit_count = 0;
    long long sync_violations = 0;

    // free view (inspect-only live rotate/tilt over the STL solids)
    FreeView fv;
    if (frames_mode && !confirm_ui) fv.init(frames_a, frames_b);
    bool free_view = false, fv_resume_playing = true;
    int  fv_count = 0;

    auto cur_a = [&]() { return frames_mode ? idA : std::string(stims[2 * trial].id); };
    auto cur_b = [&]() { return frames_mode ? idB : std::string(stims[2 * trial + 1].id); };
    // confirmatory rule: nothing is allowed until one complete playback at 1x
    auto unlocked = [&]() { return !confirm_ui || loops >= 1; };

    auto log_shown = [&] {
        ordered_json sa = {{"stim_id", cur_a()}, {"pos", "left"}};
        ordered_json sb = {{"stim_id", cur_b()}, {"pos", "right"}};
        if (frames_mode) { sa["source"] = frames_a; sb["source"] = frames_b; }
        log.log("stimulus_shown",
                {{"trial_index", trial}, {"trial_type", "pairwise"}, {"phase", "practice"},
                 {"stims", ordered_json::array({sa, sb})},
                 {"playback_duration_ms", n_frames * 1000.0 / TL_FPS},
                 {"sync", true}});
        trial_start_ms = log.elapsed_ms();
        playhead = start_frame; playing = true; loops = 0; orbiting = false;
        DebugLog::info("trial " + std::to_string(trial + 1) + "/" + std::to_string(n_trials) +
                       " started" + (blind ? "" : ": " + cur_a() + " (left) vs " + cur_b() + " (right)"));
    };

    auto log_playback = [&](const char* action, double before, double after,
                            ordered_json extra = {}) {
        ordered_json j = {{"trial_index", trial}, {"action", action},
                          {"playhead_frame_before", static_cast<int>(before)},
                          {"playhead_frame_after", static_cast<int>(after)},
                          {"loop_count", loops}};
        if (!extra.is_null()) j.update(extra);
        log.log("playback_event", j);
    };

    // ---- controls (all logged; availability depends on ui mode + unlock) ----
    auto do_toggle_play = [&] {
        if (!unlocked()) return;
        playing = !playing;
        log_playback(playing ? "play" : "pause", playhead, playhead);
    };
    auto do_stop = [&] {  // inspect only: HOLD exactly where it is (no rewind)
        playing = false;
        log_playback("stop", playhead, playhead);
    };
    auto do_replay = [&] {
        if (!unlocked()) return;
        double before = playhead;
        playhead = loop_restart; playing = true;
        log_playback("replay", before, playhead);
    };
    auto do_step = [&](int dir) {  // inspect only
        double before = playhead;
        playing = false;
        playhead = std::clamp(std::floor(playhead) + dir, 0.0, double(n_frames - 1));
        log_playback(dir > 0 ? "step_fwd" : "step_back", before, playhead);
    };
    auto do_speed = [&] {  // inspect only
        speed = (speed <= 0.26) ? 1.0 : speed * 0.5;
        log_playback("speed", playhead, playhead, {{"speed", speed}});
    };
    auto do_jump = [&](int dir) {  // inspect only
        const int f = static_cast<int>(playhead);
        int target = dir > 0 ? TL_MARKS[6].frame : 0;
        if (dir > 0) { for (auto& mk : TL_MARKS) if (mk.frame > f) { target = mk.frame; break; } }
        else { for (int i = 6; i >= 0; --i) if (TL_MARKS[i].frame < f) { target = TL_MARKS[i].frame; break; } }
        double before = playhead;
        playhead = target; playing = false;
        log_playback("jump_event", before, playhead);
    };
    // do_free_view() — toggle the inspect-only live rotate/tilt viewer.
    // Auto-pauses playback on entry, restores it on exit. Logged with the
    // final camera pose so "where they looked" is data.
    auto do_free_view = [&] {
        if (!fv.available || confirm_ui) return;
        free_view = !free_view;
        if (free_view) {
            fv_resume_playing = playing;
            playing = false;
            ++fv_count;
            log_playback("free_view_start", playhead, playhead,
                         {{"az", fv.az}, {"el", fv.el}, {"free_view_count", fv_count}});
        } else {
            playing = fv_resume_playing;
            log_playback("free_view_end", playhead, playhead,
                         {{"az", fv.az}, {"el", fv.el}});
        }
    };
    // do_inspect_shape() — the SD-15 synchronized orbit: both panes replay
    // the identical 360° camera path and return exactly where they were.
    auto do_inspect_shape = [&] {
        if (!frames_mode || !has_orbit || orbiting || !unlocked()) return;
        orbiting = true;
        orbit_resume = playhead;
        orbit_resume_playing = playing;
        playhead = 0; playing = true;
        ++orbit_count;
        log_playback("inspect_shape", orbit_resume, 0, {{"orbit_count", orbit_count}});
    };

    auto give_verdict = [&](bool left) {
        if (!unlocked()) {  // mandatory complete first playback (confirm mode)
            ++blocked_attempts;
            log.log("app_event", {{"type", "verdict_blocked_before_first_loop"},
                                  {"trial_index", trial},
                                  {"frame", static_cast<int>(playhead)}});
            DebugLog::info("verdict attempt BLOCKED (first complete playback required)");
            return;
        }
        log.log("pairwise_verdict",
                {{"trial_index", trial}, {"trial_type", "pairwise"}, {"phase", "practice"},
                 {"stim_a", cur_a()}, {"stim_b", cur_b()}, {"pos_a", "left"}, {"pos_b", "right"},
                 {"choice_side", left ? "left" : "right"},
                 {"winner", left ? cur_a() : cur_b()}, {"loser", left ? cur_b() : cur_a()},
                 {"tie", false},
                 {"rt_ms", log.elapsed_ms() - trial_start_ms},
                 {"frame_at_verdict", static_cast<int>(playhead)},
                 {"loops_watched", loops},
                 {"orbits_requested", orbit_count},
                 {"stratum", nullptr}, {"s_score", nullptr},
                 {"is_repeat_pair", false}, {"ended_on", "response"},
                 {"input", {{"device", selftest ? "selftest_auto" : "keyboard"}}}});
        DebugLog::info("verdict on trial " + std::to_string(trial + 1) + ": chose " +
                       (left ? "left" : "right"));
        ++trial;
        if (trial < n_trials) log_shown();
    };

    log_shown();

    while (!WindowShouldClose() && trial < n_trials) {
        const double in_trial = log.elapsed_ms() - trial_start_ms;

        // ---- input / script ----
        if (selftest) {
            if (confirm_ui) {
                // confirm-mode script: early verdict MUST be blocked, then a
                // legitimate verdict after the mandatory first full playback
                if (!auto_blocked_tried && in_trial > 2000) {
                    give_verdict(true);  // expected: blocked
                    auto_blocked_tried = true;
                }
                if (!shot_taken && in_trial > 5000) {
                    TakeScreenshot("confirm_selftest_screenshot.png");
                    shot_taken = true;
                    DebugLog::info("selftest: confirm-UI screenshot at frame " +
                                   std::to_string(static_cast<int>(playhead)));
                }
                if (loops >= 1 && in_trial > 8600) give_verdict(true);
            } else if (frames_mode) {
                if (!auto_scrubbed && in_trial > 800) { double b = playhead; playhead = 10.0;
                    log_playback("scrub", b, playhead); auto_scrubbed = true; }
                if (!auto_stopped && in_trial > 1400) { do_stop(); auto_stopped = true; }
                if (!auto_played && in_trial > 1800) { do_toggle_play(); auto_played = true; }
                if (!auto_stepped && in_trial > 2400) { do_step(+1); auto_stepped = true; }
                if (!auto_played2 && in_trial > 2800) { do_toggle_play(); auto_played2 = true; }
                if (!shot_taken && auto_played2 &&
                    static_cast<int>(playhead) >= TL_SCN0 + 93) {
                    TakeScreenshot("frames_selftest_screenshot.png");
                    shot_taken = true;
                    shot_at_ms = in_trial;
                    DebugLog::info("selftest: screenshot taken at frame " +
                                   std::to_string(static_cast<int>(playhead)));
                }
                // free view of the PAUSED post-tap scene (phone on the stand):
                // proves the full-scene reconstruction, not just bare solids
                if (!auto_fv && fv.available && shot_taken && in_trial > shot_at_ms + 300) {
                    do_free_view();
                    fv.az += 41.0f; fv.el += 12.0f;
                    auto_fv = true;
                }
                if (!auto_fv_shot && auto_fv && in_trial > shot_at_ms + 900) {
                    TakeScreenshot("freeview_selftest_screenshot.png");
                    auto_fv_shot = true;
                    DebugLog::info("selftest: free-view scene screenshot at frame " +
                                   std::to_string(static_cast<int>(playhead)) + " (az=" +
                                   std::to_string(fv.az) + ", el=" + std::to_string(fv.el) + ")");
                }
                if (!auto_fv_end && auto_fv && in_trial > shot_at_ms + 1300) {
                    do_free_view();
                    auto_fv_end = true;
                }
                if (in_trial > 12000 && (auto_fv_end || !fv.available)) give_verdict(true);
            } else {
                if (!auto_scrubbed && in_trial > 800) { double b = playhead; playhead = 10.0;
                    log_playback("scrub", b, playhead); auto_scrubbed = true; }
                if (!shot_taken && in_trial > 1200) {
                    TakeScreenshot("selftest_screenshot.png");
                    shot_taken = true;
                }
                if (in_trial > (trial == 0 ? 1500 : 600)) give_verdict(true);
            }
        } else {
            if (IsKeyPressed(KEY_A)) give_verdict(true);
            else if (IsKeyPressed(KEY_L)) give_verdict(false);
            if (IsKeyPressed(KEY_V)) do_free_view();
            if (free_view) {
                // rotate/tilt to any degree; SAME pose applied to both panes
                if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
                    const Vector2 d = GetMouseDelta();
                    fv.az = std::fmod(fv.az + d.x * 0.4f, 360.0f);
                    fv.el = std::clamp(fv.el + d.y * 0.3f, -10.0f, 85.0f);
                }
                fv.dist = std::clamp(fv.dist * (1.0f - GetMouseWheelMove() * 0.08f),
                                     150.0f, 1500.0f);
            } else {
                if (IsKeyPressed(KEY_SPACE)) do_toggle_play();
                if (IsKeyPressed(KEY_R)) do_replay();
                if (IsKeyPressed(KEY_I)) do_inspect_shape();
                if (!confirm_ui) {  // inspection-only tools
                    if (IsKeyPressed(KEY_X)) do_stop();
                    if (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_COMMA)) do_step(-1);
                    if (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_PERIOD)) do_step(+1);
                    if (IsKeyPressed(KEY_S)) do_speed();
                    if (IsKeyPressed(KEY_B)) do_jump(-1);
                    if (IsKeyPressed(KEY_N)) do_jump(+1);
                    Vector2 m = GetMousePosition();
                    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(m, bar)) {
                        dragging = true; drag_from = playhead; was_playing = playing; playing = false;
                    }
                    if (dragging) {
                        float u = std::clamp((m.x - bar.x) / bar.width, 0.0f, 1.0f);
                        playhead = u * (n_frames - 1);
                        if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
                            // click/drag-release STOPS exactly where released:
                            // inspect the moment, resume with SPACE when ready
                            dragging = false;
                            playing = false;
                            log_playback("scrub", drag_from, playhead);
                        }
                    }
                }
            }
        }
        if (trial >= n_trials) break;

        // ---- advance the ONE shared playhead ----
        const double rate = confirm_ui ? 1.0 : speed;  // confirm mode is always 1x
        if (playing && !dragging) {
            playhead += GetFrameTime() * TL_FPS * rate;
            if (orbiting && playhead >= TL_SCN0) {  // orbit finished: return exactly
                double b = playhead;
                playhead = orbit_resume;
                playing = orbit_resume_playing;
                orbiting = false;
                log_playback("inspect_shape_end", b, playhead);
            }
            if (playhead >= n_frames) {
                playhead = loop_restart + std::fmod(playhead - n_frames,
                                                    double(n_frames - loop_restart));
                ++loops;
                log_playback("loop", n_frames - 1, playhead);
            }
        }
        const int frame = static_cast<int>(playhead);

        // free-view offscreen panes are rendered BEFORE the main pass:
        // the full scene of the PAUSED frame, rotatable to any angle
        if (frames_mode && free_view && fv.available) {
            fv.render_pane(fv.rt_a, fv.stand_a, fv.target_a, fv.poses_a, fv.base_d_a, frame);
            fv.render_pane(fv.rt_b, fv.stand_b, fv.target_b, fv.poses_b, fv.base_d_b, frame);
        }

        // ---- draw ----
        BeginDrawing();
        ClearBackground({24, 24, 24, 255});

        // participant prompt (grounded in use, not aesthetics or criteria)
        const char* prompt = "Which would you choose for your phone in this scenario?";
        DrawText(prompt, 30, 18, 20, RAYWHITE);
        if (confirm_ui && !unlocked())
            DrawText("Watch the complete playback first.", W - 330, 22, 16, Color{240, 200, 90, 255});
        else
            DrawText("[A] choose left     [L] choose right", W - 330, 22, 16, GRAY);

        // live status: WHAT is happening, never what it means (SD-15)
        const char* status = frames_mode ? scenario_status(has_orbit ? frame : frame + TL_SCN0)
                                         : scenario_status(frame + TL_SCN0);
        if (orbiting) status = "Inspecting stand";
        if (free_view) status = "Free view - drag to rotate/tilt, wheel to zoom, V to return";
        DrawText(status, (W - MeasureText(status, 22)) / 2, 52, 22, Color{220, 220, 225, 255});

        if (!confirm_ui && !free_view)  // suppressed in free view (status line takes over)
            DrawText(TextFormat("trial %d/%d  frame %d/%d  loops %d  speed %.2fx  %s  [%s]",
                                trial + 1, n_trials, frame, n_frames, loops, speed,
                                playing ? "PLAYING" : "PAUSED",
                                frames_mode ? "frames" : "cartoon"),
                     30, 56, 14, GRAY);

        DrawRectangleLinesEx(paneL, 2, LIGHTGRAY);
        DrawRectangleLinesEx(paneR, 2, LIGHTGRAY);
        DrawText("A", static_cast<int>(paneL.x + 10), static_cast<int>(paneL.y + 8), 28, RAYWHITE);
        DrawText("B", static_cast<int>(paneR.x + 10), static_cast<int>(paneR.y + 8), 28, RAYWHITE);

        if (frames_mode && free_view && fv.available) {
            // live rotate/tilt over the real solids, one shared camera pose
            draw_seq_pane(paneL, fv.rt_a.texture, true);
            draw_seq_pane(paneR, fv.rt_b.texture, true);
        } else if (frames_mode) {
            const bool okA = seqA.ensure(frame), okB = seqB.ensure(frame);
            if (!okA || !okB) DebugLog::error("frame decode failed at index " + std::to_string(frame));
            if (seqA.loaded != seqB.loaded) ++sync_violations;
            draw_seq_pane(paneL, seqA.tex);
            draw_seq_pane(paneR, seqB.tex);
        } else {
            draw_stim_frame(paneL, stims[2 * trial], frame);
            draw_stim_frame(paneR, stims[2 * trial + 1], frame);
        }

        // timeline: confirm = plain progress + UNLABELED dots; inspect = labels
        DrawRectangleRec(bar, {60, 60, 60, 255});
        float u = static_cast<float>(playhead) / (n_frames - 1);
        DrawRectangleRec({bar.x, bar.y, bar.width * u, bar.height}, {120, 160, 220, 255});
        for (const auto& mk : TL_MARKS) {
            int mf = mk.frame - ((frames_mode && has_orbit) ? 0 : TL_SCN0);
            if (mf < 0 || mf >= n_frames) continue;
            const float ex = bar.x + bar.width * mf / float(n_frames - 1);
            if (confirm_ui) {
                DrawCircle(int(ex), int(bar.y + bar.height / 2), 3, Color{150, 150, 155, 255});
            } else {
                DrawRectangle(int(ex) - 1, int(bar.y) - 5, 2, int(bar.height) + 10,
                              Color{235, 200, 90, 255});
                DrawText(mk.name, int(ex) - MeasureText(mk.name, 10) / 2,
                         int(bar.y + bar.height) + 6, 10, Color{170, 170, 170, 255});
            }
        }
        DrawRectangleRec({bar.x + bar.width * u - 3, bar.y - 4, 6, bar.height + 8}, RAYWHITE);

        // control buttons: confirm shows the minimal set only after unlock
        {
            const float by = H - 40.0f, bh = 26.0f, gap = 6.0f;
            if (confirm_ui) {
                if (unlocked()) {
                    const bool show_orbit_btn = frames_mode && has_orbit && orbit_ondemand;
                    const int nb = show_orbit_btn ? 3 : 2;
                    const float bw = 220.0f;
                    float bx = (W - nb * bw - (nb - 1) * gap) / 2.0f;
                    auto next = [&] { float r = bx; bx += bw + gap; return Rectangle{r, by, bw, bh}; };
                    if (ui_button(next(), playing ? "Pause  (SPACE)" : "Play  (SPACE)")) do_toggle_play();
                    if (ui_button(next(), "Replay  (R)")) do_replay();
                    if (show_orbit_btn && ui_button(next(), "Inspect shape  (I)")) do_inspect_shape();
                }
            } else {
                const float bw = (W - 60.0f - 9 * gap) / 10.0f;
                float bx = 30.0f;
                auto next = [&] { float r = bx; bx += bw + gap; return Rectangle{r, by, bw, bh}; };
                if (ui_button(next(), playing ? "Pause (SPC)" : "Play (SPC)")) do_toggle_play();
                if (ui_button(next(), "Stop (X)")) do_stop();
                if (ui_button(next(), "Replay (R)")) do_replay();
                if (ui_button(next(), "< Step")) do_step(-1);
                if (ui_button(next(), "Step >")) do_step(+1);
                if (ui_button(next(), TextFormat("Spd %.2fx (S)", speed))) do_speed();
                if (ui_button(next(), "< Evt (B)")) do_jump(-1);
                if (ui_button(next(), "Evt > (N)")) do_jump(+1);
                if (ui_button(next(), "Orbit (I)")) do_inspect_shape();
                if (ui_button(next(), free_view ? "Exit view (V)" : "Free view (V)")) do_free_view();
            }
        }
        EndDrawing();
    }

    const bool completed = trial >= n_trials;
    const bool sync_ok = sync_violations == 0;
    if (frames_mode)
        DebugLog::write(sync_ok ? "INFO" : "ERROR",
                        std::string(sync_ok ? "PASS" : "FAIL") +
                            ": A/B panes stayed on the same frame index (violations = " +
                            std::to_string(sync_violations) + ")");
    // confirm-mode selftest must have seen the early verdict get blocked
    bool confirm_gate_ok = true;
    if (selftest && confirm_ui) {
        confirm_gate_ok = blocked_attempts >= 1;
        DebugLog::write(confirm_gate_ok ? "INFO" : "ERROR",
                        std::string(confirm_gate_ok ? "PASS" : "FAIL") +
                            ": early verdict was blocked before first complete playback");
    }
    log.log("session_end",
            {{"n_trials_planned", n_trials},
             {"n_trials_completed", trial},
             {"completed", completed},
             {"abort_reason", completed ? ordered_json(nullptr) : ordered_json("window_closed")},
             {"validity", {{"replay_check", "n/a-skeleton"},
                           {"calibration_gate", "n/a-skeleton"},
                           {"sync_violations", sync_violations},
                           {"verdicts_blocked", blocked_attempts},
                           {"completed", completed}}},
             {"duration_s", log.elapsed_ms() / 1000.0}});
    seqA.unload();
    seqB.unload();
    CloseWindow();
    const int rc = (completed && sync_ok && confirm_gate_ok) ? 0 : 1;
    DebugLog::info(std::string("session end: ") + (completed ? "completed" : "ABORTED") +
                   ", trials " + std::to_string(trial) + "/" + std::to_string(n_trials) +
                   ", exit code " + std::to_string(rc));
    return rc;
}
