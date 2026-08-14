#pragma once
// ---------------------------------------------------------------------------
// ui_common.hpp — UI pieces shared by the two-dir player (main.cpp) and the
// full session runner (run_session.hpp): frame-sequence streaming, buttons,
// pane drawing.
// ---------------------------------------------------------------------------

#include <algorithm>
#include <cstdarg>
#include <cstdio>
#include <filesystem>
#include <string>
#include <vector>

#include "raylib.h"

#include "common/debug_log.hpp"

// raylib_trace_to_debug() — raylib's internal messages -> DebugLog file.
// Install with SetTraceLogCallback BEFORE InitWindow.
inline void raylib_trace_to_debug(int logLevel, const char* text, va_list args) {
    char buf[1024];
    std::vsnprintf(buf, sizeof(buf), text, args);
    const char* lvl = (logLevel >= 5) ? "ERROR" : (logLevel == 4) ? "WARN" : "INFO";
    DebugLog::write(std::string("RAYLIB-") + lvl, buf);
}

// FrameSeq — streaming player for one frozen PNG sequence: decodes a frame
// only when the index changes; texture reused via UpdateTexture. reset()
// allows one object to serve many variants across trials.
struct FrameSeq {
    std::vector<std::string> files;
    Texture2D tex{};
    int loaded = -1;

    bool load_dir(const std::string& dir) {
        files.clear();
        loaded = -1;
        std::error_code ec;
        for (const auto& e : std::filesystem::directory_iterator(dir, ec)) {
            const std::string n = e.path().filename().string();
            if (n.rfind("frame_", 0) == 0 && e.path().extension() == ".png")
                files.push_back(e.path().string());
        }
        std::sort(files.begin(), files.end());
        return !files.empty();
    }
    bool ensure(int idx) {
        if (idx == loaded) return true;
        if (idx < 0 || idx >= int(files.size())) return false;
        Image im = LoadImage(files[static_cast<size_t>(idx)].c_str());
        if (im.data == nullptr) return false;
        if (tex.id == 0) tex = LoadTextureFromImage(im);
        else UpdateTexture(tex, im.data);
        UnloadImage(im);
        loaded = idx;
        return true;
    }
    void invalidate() { loaded = -1; }  // force redecode (after load_dir with same tex)
    void unload() {
        if (tex.id) { UnloadTexture(tex); tex = Texture2D{}; }
        loaded = -1;
    }
};

// ui_button() — minimal immediate-mode button; true on click.
inline bool ui_button(Rectangle r, const char* label) {
    const Vector2 m = GetMousePosition();
    const bool hover = CheckCollisionPointRec(m, r);
    DrawRectangleRec(r, hover ? Color{80, 80, 92, 255} : Color{55, 55, 62, 255});
    DrawRectangleLinesEx(r, 1, Color{120, 120, 130, 255});
    const int tw = MeasureText(label, 14);
    DrawText(label, int(r.x + (r.width - tw) / 2), int(r.y + (r.height - 14) / 2), 14, RAYWHITE);
    return hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

// draw_seq_pane() — current frame fitted into a pane (aspect kept; NO
// per-variant zoom — every pane uses the identical mapping). flip_y for
// render-texture sources.
inline void draw_seq_pane(const Rectangle& pane, const Texture2D& tex, bool flip_y = false) {
    if (tex.id == 0) return;
    const float sx = (pane.width - 8) / tex.width, sy = (pane.height - 8) / tex.height;
    const float s = std::min(sx, sy);
    const float w = tex.width * s, h = tex.height * s;
    const Rectangle dst = {pane.x + (pane.width - w) / 2, pane.y + (pane.height - h) / 2, w, h};
    DrawTexturePro(tex, {0, 0, float(tex.width), flip_y ? -float(tex.height) : float(tex.height)},
                   dst, {0, 0}, 0, WHITE);
}
