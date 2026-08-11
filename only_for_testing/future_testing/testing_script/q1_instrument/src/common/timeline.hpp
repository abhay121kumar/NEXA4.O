#pragma once
// ---------------------------------------------------------------------------
// timeline.hpp — the ONE shared playback timeline (generator + session agree
// by compiling the same constants; the artifact's hashes.json repeats them
// for audit).
//
// Structure (Stage B.1):
//   PHASE 1  frames [0, TL_ORBIT)            controlled 360° geometry orbit
//   settle   frames [TL_ORBIT, TL_SCN0)      camera holds the canonical view
//   PHASE 2  frames [TL_SCN0, TL_TOTAL)      4D usage scenario, fixed camera
//
// The camera path is part of the frozen artifact: same orbit, same speed,
// same return-to-canonical for every variant and both A/B panes.
// ---------------------------------------------------------------------------

constexpr int TL_FPS    = 30;   // fixed logical timestep, steps per second
constexpr int TL_ORBIT  = 60;   // 2.0 s full 360° inspection orbit
constexpr int TL_SETTLE = 15;   // 0.5 s hold at the canonical view
constexpr int TL_SCN0   = TL_ORBIT + TL_SETTLE;  // scenario start frame (75)

// scenario beats, RELATIVE to TL_SCN0 (identical to the Stage B timeline)
constexpr int SC_INSERT = 30, SC_SEATED = 45, SC_TAP = 90, SC_DISTURB = 120,
              SC_REMOVE = 140, SC_LEN = 165;

constexpr int TL_TOTAL = TL_SCN0 + SC_LEN;  // 240 frames = 8.0 s

// scenario_status() — the live "what is happening" line shown to the person.
// STRICT RULE (SD-15): this describes WHAT event occurs, never what it MEANS.
// No stability/quality/wobble/risk/class words are ever displayed.
inline const char* scenario_status(int frame) {
    if (frame < TL_SCN0) return "Inspecting stand";
    const int s = frame - TL_SCN0;
    if (s < SC_INSERT) return "Phone approaching";
    if (s < SC_SEATED) return "Phone placed";
    if (s < SC_TAP - 6) return "Phone released";
    if (s < SC_DISTURB) return "Screen tapped";
    if (s < SC_REMOVE) return "Table disturbed";
    return "Phone removed";
}

// Timeline marks: positions for scrub-bar markers. Confirmatory mode draws
// them as small UNLABELED dots; inspection mode may show the names.
struct TlMark { int frame; const char* name; };
inline constexpr TlMark TL_MARKS[7] = {
    {0, "orbit"},
    {TL_SCN0, "start"},
    {TL_SCN0 + SC_INSERT, "insert"},
    {TL_SCN0 + SC_SEATED, "settle"},
    {TL_SCN0 + SC_TAP, "tap"},
    {TL_SCN0 + SC_DISTURB, "jolt"},
    {TL_SCN0 + SC_REMOVE, "remove"},
};
