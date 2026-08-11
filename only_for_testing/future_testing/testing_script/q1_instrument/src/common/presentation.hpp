#pragma once
// ---------------------------------------------------------------------------
// presentation.hpp — the ONE neutral presentation shared by the offline
// artifact renderer (q1_generator) and the live free-view inspector
// (q1_session, inspect mode only).
//
// SD-15: neutral appearance identical across all candidates; no color ever
// encodes stability, quality, stratum, calibration status, or behavior
// class. The light is a depth cue, not a preference signal.
// ---------------------------------------------------------------------------

#include "raylib.h"
#include "raymath.h"

// Artifact raster format: fixed for the whole stimulus set.
constexpr int ART_W = 640, ART_H = 720;

// Neutral palette (identical for every variant):
inline constexpr Color COL_BG     = {225, 225, 228, 255};  // light neutral gray
inline constexpr Color COL_TABLE  = {188, 188, 190, 255};  // table slab
inline constexpr Color COL_STAND  = {148, 148, 153, 255};  // medium gray
inline constexpr Color COL_PHONE  = {72, 72, 78, 255};     // dark gray (not black)
inline constexpr Color COL_FINGER = {205, 172, 150, 255};  // neutral skin-tone proxy

// load_plain_shader() — minimal directional-light shader (ambient + one
// fixed light). Same shading in the offline artifacts and the live viewer.
inline Shader load_plain_shader() {
    static const char* vs = R"(#version 330
in vec3 vertexPosition; in vec3 vertexNormal;
uniform mat4 mvp; uniform mat4 matModel; uniform mat4 matNormal;
out vec3 fragNormal;
void main() {
    fragNormal = normalize(vec3(matNormal * vec4(vertexNormal, 0.0)));
    gl_Position = mvp * vec4(vertexPosition, 1.0);
})";
    static const char* fs = R"(#version 330
in vec3 fragNormal;
uniform vec4 colDiffuse; uniform vec3 lightDir;
out vec4 finalColor;
void main() {
    float d = max(dot(normalize(fragNormal), -normalize(lightDir)), 0.0);
    finalColor = vec4(colDiffuse.rgb * (0.45 + 0.55 * d), colDiffuse.a);
})";
    Shader sh = LoadShaderFromMemory(vs, fs);
    const int loc = GetShaderLocation(sh, "lightDir");
    const Vector3 light = Vector3Normalize({-0.35f, -0.45f, -0.80f});
    SetShaderValue(sh, loc, &light, SHADER_UNIFORM_VEC3);
    return sh;
}
