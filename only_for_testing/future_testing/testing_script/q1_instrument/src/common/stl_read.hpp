#pragma once
// ---------------------------------------------------------------------------
// stl_read.hpp — read a binary STL (the generator's audit files) back into a
// raylib Mesh, so q1_session's inspect-only "free view" can live-render the
// actual solid the subject sees in the frozen artifacts.
//
// Normals are recomputed from the winding (flat shading) — same look as the
// offline renderer's meshgl_to_model().
// ---------------------------------------------------------------------------

#include <cstdint>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>

#include "raylib.h"
#include "raymath.h"

// read_binary_stl() — returns an uploaded raylib Mesh; mesh.vertexCount == 0
// on any failure (missing file, truncated data, absurd triangle count).
inline Mesh read_binary_stl(const std::string& path) {
    Mesh mesh{};
    std::ifstream f(path, std::ios::binary);
    if (!f) return mesh;
    char header[80];
    f.read(header, 80);
    uint32_t ntri = 0;
    f.read(reinterpret_cast<char*>(&ntri), 4);
    if (!f.good() || ntri == 0 || ntri > 2'000'000) return mesh;

    std::vector<float> tri(9);
    mesh.vertexCount = int(ntri) * 3;
    mesh.triangleCount = int(ntri);
    mesh.vertices = static_cast<float*>(MemAlloc(mesh.vertexCount * 3 * sizeof(float)));
    mesh.normals  = static_cast<float*>(MemAlloc(mesh.vertexCount * 3 * sizeof(float)));
    for (uint32_t t = 0; t < ntri; ++t) {
        float nrm[3];
        uint16_t attr;
        f.read(reinterpret_cast<char*>(nrm), 12);
        f.read(reinterpret_cast<char*>(tri.data()), 36);
        f.read(reinterpret_cast<char*>(&attr), 2);
        if (!f.good()) { mesh.vertexCount = 0; return mesh; }
        const Vector3 a = {tri[0], tri[1], tri[2]}, b = {tri[3], tri[4], tri[5]},
                      c = {tri[6], tri[7], tri[8]};
        const Vector3 n = Vector3Normalize(
            Vector3CrossProduct(Vector3Subtract(b, a), Vector3Subtract(c, a)));
        const Vector3 v[3] = {a, b, c};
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
    return mesh;
}
