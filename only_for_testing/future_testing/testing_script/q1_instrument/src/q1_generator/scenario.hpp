#pragma once
// ---------------------------------------------------------------------------
// scenario.hpp — offline fixed-timestep renderer: one parameter/behavior
// state -> frozen 4D artifact (PNG frame sequence + hashes).  Stage B.1.
//
// SCOPE GUARD (user-set): deterministic, inspectable presentation of the
// scaffolded consequences. Fixed plain light, plain neutral background.
// NO cinematic polish, NO materials, NO realism claims.
//
// Stage B.1 presentation rules (SD-15):
//   - Timeline = controlled 360° geometry orbit -> settle -> usage scenario
//     with a FIXED camera during behavior (object motion must be
//     distinguishable from camera motion). Camera path is part of the
//     frozen artifact and identical for every variant.
//   - ONE global camera framing chosen from the envelope of ALL candidates
//     (no per-variant zoom — perceived size differences are real data).
//   - Neutral appearance identical across variants: no color ever encodes
//     stability, quality, stratum, calibration status, or behavior class.
//   - Finger = minimal rounded contact proxy (capsule), instantly readable
//     as "something taps the phone".
//
// Determinism: every frame is a pure function of (params, behavior, frame
// index) — poses closed-form, never integrated. Rendering runs offline at
// the fixed logical timestep; the artifact is then frozen by SHA-256 hashes.
//
// World axes match stand.hpp: x = width, y = depth (+y back), z = up, mm.
// ---------------------------------------------------------------------------

#include <cmath>
#include <cstdio>
#include <filesystem>
#include <string>
#include <vector>

#include "raylib.h"
#include "raymath.h"
#include "rlgl.h"

#include "common/debug_log.hpp"
#include "common/presentation.hpp"  // ART_W/H, neutral palette, plain shader
#include "common/sha256.hpp"
#include "common/stand.hpp"
#include "common/timeline.hpp"

// ------------------------------------------------------------------ poses --
// FramePose — everything the draw pass needs for one SCENARIO frame.
struct FramePose {
    float rock_deg = 0;        // assembly rotation about the rear base edge
    float shake_mm = 0;        // lateral table shake during the disturbance
    Vector3 phone_pos{};       // phone cube center, world mm
    float phone_recline_deg = 0;
    bool phone_on_stand = true;
    bool phone_visible = true;
    bool finger_visible = false;
    Vector3 finger_tip{};      // fingertip contact point (capsule tip)
    float finger_push = 0;     // 0..1 push-in amount at contact
};

// damped_rock() — one rocking impulse: damped 3 Hz sine starting at t0.
inline float damped_rock(int s, int start, double amp_deg, double decay) {
    if (s < start || amp_deg <= 0) return 0.0f;
    const double t = (s - start) / double(TL_FPS);
    return float(amp_deg * std::sin(2.0 * 3.14159265358979 * 3.0 * t) * std::exp(-decay * t));
}

// pose_at_frame() — closed-form world state for one frame of the FULL
// timeline. Orbit/settle phase: stand alone at rest (geometry inspection).
// Scenario phase: the consequence script, derived from the SAME
// parameter/behavior state that built the geometry (lawfulness, SD-1).
inline FramePose pose_at_frame(const StandParams& p, const Behavior& b, int frame) {
    FramePose out;
    if (frame < TL_SCN0) {  // orbit + settle: bare stand, nothing else
        out.phone_visible = false;
        return out;
    }
    const int s = frame - TL_SCN0;  // scenario-relative frame
    const double deg = 180.0 / 3.14159265358979;
    const double th = p.tilt_deg / deg;

    const bool static_fall = b.tips && b.crit_deg <= 0.01;
    int fall_start = -1;
    if (static_fall) fall_start = SC_SEATED + 5;
    else if (b.tips) fall_start = (b.tap_rock_deg >= b.crit_deg) ? SC_TAP : SC_DISTURB;
    const bool slides = b.slides && !static_fall;

    const double seat_y = p.lip_t + 2.0 + (PHONE_L / 2.0) * std::cos(th);
    const double seat_z = p.base_t + (PHONE_L / 2.0) * std::sin(th);
    const float recline = float(90.0 - p.tilt_deg);

    // ---- phone path ----
    if (s < SC_INSERT) {
        const float u = s / float(SC_INSERT);
        out.phone_pos = {0, float(seat_y - 55.0 * (1 - u)), float(seat_z + 120.0 * (1 - u))};
        out.phone_recline_deg = recline * u;
        out.phone_on_stand = false;
    } else if (s < SC_SEATED) {
        const float u = (s - SC_INSERT) / float(SC_SEATED - SC_INSERT);
        out.phone_pos = {0, float(seat_y - 4.0 * (1 - u)), float(seat_z)};
        out.phone_recline_deg = recline;
        out.phone_on_stand = false;
    } else {
        out.phone_pos = {0, float(seat_y), float(seat_z)};
        out.phone_recline_deg = recline;
        out.phone_on_stand = true;
    }

    // ---- rocking / falling ----
    if (fall_start >= 0 && s >= fall_start) {
        const double t = s - fall_start;
        out.rock_deg = float(std::min(90.0, b.crit_deg + 0.08 * t * t));
    } else {
        out.rock_deg = damped_rock(s, SC_INSERT, std::min(4.0, b.dist_rock_deg * 0.5),
                                   b.wobble_decay) +
                       damped_rock(s, SC_TAP, b.tap_rock_deg, b.wobble_decay) +
                       damped_rock(s, SC_DISTURB, b.dist_rock_deg, b.wobble_decay);
    }

    // ---- slide failure ----
    if (slides && s >= SC_SEATED + 15) {
        const float u = std::min(1.0f, (s - (SC_SEATED + 15)) / 25.0f);
        out.phone_on_stand = false;
        out.phone_pos = {0, float(seat_y - 60.0 * u),
                         float(seat_z * (1.0 - u) + (PHONE_T / 2.0) * u)};
        out.phone_recline_deg = recline + (90.0f - recline) * u;
    }

    // ---- removal ----
    if (!slides && fall_start < 0 && s >= SC_REMOVE) {
        const float u = (s - SC_REMOVE) / float(SC_LEN - SC_REMOVE);
        out.phone_on_stand = false;
        out.phone_pos = {0, float(seat_y - 40.0 * u), float(seat_z + 150.0 * u)};
        out.phone_visible = u < 0.95f;
    }

    // ---- fingertip: approach -> contact+push -> retract (capsule proxy) ----
    const bool tappable = !slides && (fall_start < 0 || fall_start >= SC_TAP);
    if (tappable && s >= SC_TAP - 8 && s < SC_TAP + 10) {
        out.finger_visible = true;
        const float u = (s - (SC_TAP - 8)) / 18.0f;             // 0..1 over the window
        const float travel = 34.0f;
        // triangular in-out: 0 -> contact at u=0.5 -> retracted at u=1
        const float dist_out = travel * std::fabs(u - 0.5f) * 2.0f;
        out.finger_push = (dist_out < 3.0f) ? (1.0f - dist_out / 3.0f) : 0.0f;
        const float contact_y = float(seat_y - PHONE_T * 0.5f - 2.0f);
        out.finger_tip = {0, contact_y - dist_out + out.finger_push * 2.0f,
                          float(b.phone_top_z - 20.0)};
    }

    // ---- table shake during the disturbance ----
    if (s >= SC_DISTURB && s < SC_DISTURB + 12)
        out.shake_mm = float(2.5 * std::sin((s - SC_DISTURB) * 1.9) *
                             (1.0 - (s - SC_DISTURB) / 12.0));
    return out;
}

// ------------------------------------------------------------------ camera --
// SceneCam — the ONE global framing, chosen from the envelope of ALL
// candidates (with margin), frozen for the whole stimulus set. Canonical
// view: lower three-quarter (azimuth ~38°, elevation ~18°) so base depth,
// lip, support tilt, side profile, and rocking are all simultaneously
// visible. Azimuth 0 = looking at the front (from -y).
struct SceneCam {
    Vector3 target{};
    float dist = 380.0f;
    float az0_deg = 38.0f;
    float el_deg = 18.0f;
    float fovy = 40.0f;
};

// make_scene_cam() — global viewing envelope over every candidate: bounding
// content = stand (incl. full fallen reach), seated phone, slide path,
// fingertip. The removal fly-away may exit the top of frame (departure).
// NO per-variant zoom: one distance for all (real size differences remain).
inline SceneCam make_scene_cam(const std::vector<StandParams>& ps,
                               const std::vector<Behavior>& bs) {
    float x_ext = 0, y_min = -85.0f, y_max = 0, z_max = 0;
    for (size_t i = 0; i < ps.size(); ++i) {
        x_ext = std::max(x_ext, float(ps[i].base_w) / 2 + 15.0f);
        y_max = std::max(y_max, float(ps[i].base_d + ps[i].sup_len) + 10.0f);  // fallen reach
        z_max = std::max(z_max, float(bs[i].phone_top_z) + 25.0f);
    }
    SceneCam sc;
    sc.target = {0, (y_min + y_max) * 0.5f, z_max * 0.42f};
    const float dy = std::max(std::fabs(y_min - sc.target.y), std::fabs(y_max - sc.target.y));
    const float dz = std::max(std::fabs(z_max - sc.target.z), sc.target.z);
    const float radius = std::sqrt(x_ext * x_ext + dy * dy + dz * dz);
    sc.dist = radius * 2.35f;  // margin factor, validated by visual inspection
    return sc;
}

// camera_at_frame() — the deterministic camera path: full 360° orbit during
// the inspection phase, then EXACTLY the canonical view for settle+scenario.
inline Camera3D camera_at_frame(const SceneCam& sc, int frame) {
    float az = sc.az0_deg;
    if (frame < TL_ORBIT) az += 360.0f * frame / float(TL_ORBIT);
    const float azr = az * DEG2RAD, elr = sc.el_deg * DEG2RAD;
    Camera3D cam{};
    cam.target = sc.target;
    cam.position = {sc.target.x + sc.dist * std::cos(elr) * std::sin(azr),
                    sc.target.y - sc.dist * std::cos(elr) * std::cos(azr),
                    sc.target.z + sc.dist * std::sin(elr)};
    cam.up = {0, 0, 1};
    cam.fovy = sc.fovy;
    cam.projection = CAMERA_PERSPECTIVE;
    return cam;
}

// -------------------------------------------------------------- rendering --
// meshgl_to_model() — Manifold mesh -> raylib model with FLAT per-face
// normals (unindexed). Flat shading is deliberately plain.
inline Model meshgl_to_model(const manifold::MeshGL& m) {
    const uint32_t np = m.numProp;
    const int ntri = int(m.triVerts.size() / 3);
    Mesh mesh{};
    mesh.vertexCount = ntri * 3;
    mesh.triangleCount = ntri;
    mesh.vertices = static_cast<float*>(MemAlloc(mesh.vertexCount * 3 * sizeof(float)));
    mesh.normals  = static_cast<float*>(MemAlloc(mesh.vertexCount * 3 * sizeof(float)));
    for (int t = 0; t < ntri; ++t) {
        Vector3 v[3];
        for (int k = 0; k < 3; ++k) {
            const uint32_t idx = m.triVerts[t * 3 + k];
            v[k] = {m.vertProperties[idx * np], m.vertProperties[idx * np + 1],
                    m.vertProperties[idx * np + 2]};
        }
        const Vector3 n = Vector3Normalize(
            Vector3CrossProduct(Vector3Subtract(v[1], v[0]), Vector3Subtract(v[2], v[0])));
        for (int k = 0; k < 3; ++k) {
            mesh.vertices[(t * 3 + k) * 3 + 0] = v[k].x;
            mesh.vertices[(t * 3 + k) * 3 + 1] = v[k].y;
            mesh.vertices[(t * 3 + k) * 3 + 2] = v[k].z;
            mesh.normals[(t * 3 + k) * 3 + 0] = n.x;
            mesh.normals[(t * 3 + k) * 3 + 1] = n.y;
            mesh.normals[(t * 3 + k) * 3 + 2] = n.z;
        }
    }
    UploadMesh(&mesh, false);
    return LoadModelFromMesh(mesh);
}

// RenderRig — the fixed presentation: shared shader, global camera spec,
// prop models. Constructed once; identical for every variant and run.
struct RenderRig {
    RenderTexture2D rt{};
    Shader shader{};
    SceneCam cam{};
    Model phone{}, table{}, finger_cyl{}, finger_tip{};

    void init(const SceneCam& scene_cam) {
        rt = LoadRenderTexture(ART_W, ART_H);
        shader = load_plain_shader();  // common/presentation.hpp (light preset inside)
        cam = scene_cam;
        phone = LoadModelFromMesh(GenMeshCube(PHONE_W, PHONE_T, PHONE_L));
        table = LoadModelFromMesh(GenMeshCube(460, 420, 3));
        // fingertip proxy: short cylinder (axis +Y = approach direction) + round tip
        finger_cyl = LoadModelFromMesh(GenMeshCylinder(6.5f, 34.0f, 16));
        finger_tip = LoadModelFromMesh(GenMeshSphere(6.5f, 12, 12));
        for (Model* m : {&phone, &table, &finger_cyl, &finger_tip})
            m->materials[0].shader = shader;
    }
    void deinit() {
        UnloadModel(phone);
        UnloadModel(table);
        UnloadModel(finger_cyl);
        UnloadModel(finger_tip);
        UnloadShader(shader);
        UnloadRenderTexture(rt);
    }
};

// draw_frame() — render one timeline frame of one variant. Pure function of
// (pose, camera(frame), models): no state carried between frames.
inline void draw_frame(RenderRig& rig, Model& stand, const StandParams& p, int frame,
                       const FramePose& fp) {
    const Camera3D cam = camera_at_frame(rig.cam, frame);
    BeginTextureMode(rig.rt);
    ClearBackground(COL_BG);
    BeginMode3D(cam);

    rlPushMatrix();
    rlTranslatef(fp.shake_mm, 0, 0);

    // table surface (plain slab under everything)
    DrawModel(rig.table, {0, 90, -1.5f}, 1.0f, COL_TABLE);

    // stand (+ phone while it rides the stand) rocks about the rear base edge
    rlPushMatrix();
    rlTranslatef(0, float(p.base_d), 0);
    rlRotatef(fp.rock_deg, 1, 0, 0);
    rlTranslatef(0, -float(p.base_d), 0);
    DrawModel(stand, {0, 0, 0}, 1.0f, COL_STAND);
    if (fp.phone_visible && fp.phone_on_stand)
        DrawModelEx(rig.phone, fp.phone_pos, {1, 0, 0}, -fp.phone_recline_deg,
                    {1, 1, 1}, COL_PHONE);
    rlPopMatrix();

    // phone when independent of the stand (approach, slide, removal)
    if (fp.phone_visible && !fp.phone_on_stand)
        DrawModelEx(rig.phone, fp.phone_pos, {1, 0, 0}, -fp.phone_recline_deg,
                    {1, 1, 1}, COL_PHONE);

    // fingertip capsule: cylinder extends AWAY from the contact point (-y),
    // rounded tip at the contact point — reads as "something taps the phone"
    if (fp.finger_visible) {
        DrawModelEx(rig.finger_cyl, {fp.finger_tip.x, fp.finger_tip.y - 34.0f, fp.finger_tip.z},
                    {1, 0, 0}, 0, {1, 1, 1}, COL_FINGER);
        DrawModel(rig.finger_tip, fp.finger_tip, 1.0f, COL_FINGER);
    }

    rlPopMatrix();
    EndMode3D();
    EndTextureMode();
}

// ArtifactHashes — what render_variant() returns for the manifest.
struct ArtifactHashes {
    std::vector<std::string> frame_sha256;
    std::string sequence_sha256;  // sha256 over the concatenated frame hashes
};

// render_variant() — full offline pass: TL_TOTAL fixed-timestep frames
// (orbit + settle + scenario) -> PNG files + per-frame & sequence SHA-256.
inline ArtifactHashes render_variant(RenderRig& rig, const StandParams& p,
                                     const Behavior& b, const manifold::MeshGL& mesh,
                                     const std::string& out_dir) {
    std::filesystem::create_directories(out_dir);
    Model stand = meshgl_to_model(mesh);
    stand.materials[0].shader = rig.shader;

    ArtifactHashes out;
    Sha256 seq;
    for (int f = 0; f < TL_TOTAL; ++f) {
        draw_frame(rig, stand, p, f, pose_at_frame(p, b, f));
        Image img = LoadImageFromTexture(rig.rt.texture);
        ImageFlipVertical(&img);
        char name[32];
        std::snprintf(name, sizeof(name), "frame_%04d.png", f);
        const std::string path = out_dir + "/" + name;
        ExportImage(img, path.c_str());
        UnloadImage(img);
        const std::string fh = sha256_file_hex(path);
        seq.update(fh.data(), fh.size());
        out.frame_sha256.push_back(fh);
    }
    out.sequence_sha256 = seq.hex_digest();
    UnloadModel(stand);
    return out;
}

// write_contact_sheet() — plain montage PNG (variants x key frames), an
// inspection aid only, never part of the frozen artifact.
inline bool write_contact_sheet(const std::string& sheet_path,
                                const std::vector<std::string>& variant_dirs,
                                const std::vector<int>& frames) {
    const int tw = 240, thh = 270;
    Image sheet = GenImageColor(tw * int(frames.size()), thh * int(variant_dirs.size()),
                                Color{30, 30, 30, 255});
    for (size_t r = 0; r < variant_dirs.size(); ++r)
        for (size_t c = 0; c < frames.size(); ++c) {
            char name[32];
            std::snprintf(name, sizeof(name), "frame_%04d.png", frames[c]);
            Image cell = LoadImage((variant_dirs[r] + "/" + name).c_str());
            if (cell.data == nullptr) { UnloadImage(sheet); return false; }
            ImageResize(&cell, tw, thh);
            ImageDraw(&sheet, cell,
                      {0, 0, float(cell.width), float(cell.height)},
                      {float(c * tw), float(r * thh), float(tw), float(thh)}, WHITE);
            UnloadImage(cell);
        }
    const bool ok = ExportImage(sheet, sheet_path.c_str());
    UnloadImage(sheet);
    return ok;
}
