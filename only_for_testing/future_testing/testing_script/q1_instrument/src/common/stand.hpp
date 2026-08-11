#pragma once
// ---------------------------------------------------------------------------
// stand.hpp — the hidden parametric phone stand: geometry + behavior.
//
// ONE PARAMETER STATE drives BOTH the real manifold geometry (what the person
// sees) and the deterministic behavior rules (what the object does). This is
// the lawfulness requirement (SD-1, design v4 §2): a stand that looks stable
// must be one the rules also call stable, because both derive from the same
// numbers. Geometry is hidden disposable scaffolding — never shown as a
// representation, never edited by the subject.
//
// Contents:
//   StandParams      — the full parameter state of one variant
//   build_stand()    — parameters -> watertight Manifold solid (mm units)
//   mesh_volume_com()— volume + center of mass from the triangle mesh
//   compute_behavior()— parameters + mass properties -> temporal consequences
//   write_binary_stl()— mesh -> STL file (generator audit trail, Q9-ready)
//
// All behavior constants are SCAFFOLDING CALIBRATION CONSTANTS: arbitrary but
// fixed, chosen only to make the 30 variants span visibly different
// consequences. They get frozen into the manifest; they claim no physical
// fidelity beyond ordinal plausibility (bigger base => harder to tip).
// ---------------------------------------------------------------------------

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <numbers>
#include <string>

#include "manifold/manifold.h"

#include "common/phone.hpp"

// ------------------------------------------------------------ parameters --
// All lengths in mm. Axes: x = width (left/right), y = depth (0 = front,
// +y = back), z = up. The phone leans back against the support plate.
struct StandParams {
    std::string id;          // stable stimulus id, e.g. "v017"
    double base_w   = 90.0;  // base plate width
    double base_d   = 85.0;  // base plate depth (front->back)
    double base_t   = 5.0;   // base plate thickness ("material proxy")
    double tilt_deg = 65.0;  // support angle from HORIZONTAL (55..78)
    double sup_len  = 110.0; // support plate length along its slope
    double sup_t    = 6.0;   // support plate thickness
    double lip_h    = 16.0;  // front lip height above base top
    double lip_t    = 6.0;   // front lip thickness
    double slot_w   = 14.0;  // cable slot width in the lip (0 = no slot)
};

// Phone dummy: see common/phone.hpp (shared with the session free view).

// PLA density 1.24 g/cm^3 = 1.24e-3 g/mm^3, times 0.6 infill proxy.
constexpr double STAND_DENSITY_G_MM3 = 1.24e-3 * 0.6;

// ------------------------------------------------------------- geometry --
// build_stand() — assemble the solid from four primitive volumes:
//   base plate  +  tilted back-support plate  +  front lip  -  cable slot
// Every operation is a Manifold boolean on axis-aligned cubes (rotated as
// solids), so the result is guaranteed watertight/manifold by the library.
inline manifold::Manifold build_stand(const StandParams& p) {
    using manifold::Manifold;
    using manifold::vec3;

    // base plate: x centered, y from 0 (front) to base_d (back), z from 0
    Manifold base = Manifold::Cube(vec3{p.base_w, p.base_d, p.base_t})
                        .Translate(vec3{-p.base_w / 2.0, 0.0, 0.0});

    // back support: starts vertical (extends +z), rotated about X by
    // (tilt-90) so it leans back toward +y; foot sunk 2mm into the base so
    // the union is a single solid. Slightly narrower than the base.
    const double sup_w = p.base_w * 0.9;
    Manifold support = Manifold::Cube(vec3{sup_w, p.sup_t, p.sup_len})
                           .Translate(vec3{-sup_w / 2.0, 0.0, 0.0})
                           .Rotate(p.tilt_deg - 90.0, 0.0, 0.0)
                           .Translate(vec3{0.0, p.base_d * 0.45, p.base_t - 2.0});

    // front lip: full width bar at the very front edge
    Manifold lip = Manifold::Cube(vec3{p.base_w, p.lip_t, p.base_t + p.lip_h})
                       .Translate(vec3{-p.base_w / 2.0, 0.0, 0.0});

    Manifold stand = base + support + lip;

    // cable slot: notch cut down through the lip's upper half (skipped if 0)
    if (p.slot_w > 0.5) {
        Manifold slot = Manifold::Cube(vec3{p.slot_w, p.lip_t * 3.0, p.lip_h})
                            .Translate(vec3{-p.slot_w / 2.0, -p.lip_t,
                                            p.base_t + p.lip_h * 0.45});
        stand = stand - slot;
    }
    return stand;
}

// -------------------------------------------------------- mass properties --
// mesh_volume_com() — volume (mm^3) and center of mass of a closed triangle
// mesh via the signed-tetrahedron sum (divergence theorem). Computed from the
// actual output mesh, not from the input parameters, so the numbers stay true
// even if the boolean operations trim material (e.g., the cable slot).
struct VolumeCom {
    double volume_mm3 = 0.0;
    double com_x = 0.0, com_y = 0.0, com_z = 0.0;
};

inline VolumeCom mesh_volume_com(const manifold::MeshGL& m) {
    double v6 = 0.0;                 // 6 * signed volume
    double cx = 0.0, cy = 0.0, cz = 0.0;  // centroid accumulator * 24
    const auto& P = m.vertProperties;
    const uint32_t np = m.numProp;
    for (size_t t = 0; t + 2 < m.triVerts.size(); t += 3) {
        const uint32_t ia = m.triVerts[t], ib = m.triVerts[t + 1], ic = m.triVerts[t + 2];
        const double ax = P[ia * np], ay = P[ia * np + 1], az = P[ia * np + 2];
        const double bx = P[ib * np], by = P[ib * np + 1], bz = P[ib * np + 2];
        const double cx3 = P[ic * np], cy3 = P[ic * np + 1], cz3 = P[ic * np + 2];
        // signed volume of tetra (origin, a, b, c) * 6
        const double d = ax * (by * cz3 - bz * cy3) - ay * (bx * cz3 - bz * cx3) +
                         az * (bx * cy3 - by * cx3);
        v6 += d;
        cx += d * (ax + bx + cx3);
        cy += d * (ay + by + cy3);
        cz += d * (az + bz + cz3);
    }
    VolumeCom out;
    out.volume_mm3 = v6 / 6.0;
    if (std::abs(v6) > 1e-9) {
        out.com_x = cx / (4.0 * v6);
        out.com_y = cy / (4.0 * v6);
        out.com_z = cz / (4.0 * v6);
    }
    return out;
}

// ---------------------------------------------------------------- behavior --
// Behavior outcome classes, ordinal from worst to best. This ordering is the
// behavior-outcome component of the S-score (design v4 §3).
enum class Outcome : int { TIPS = 0, ROCKS_LARGE = 1, ROCKS_SMALL = 2, STABLE = 3 };

inline const char* outcome_name(Outcome o) {
    switch (o) {
        case Outcome::TIPS: return "tips";
        case Outcome::ROCKS_LARGE: return "rocks_large";
        case Outcome::ROCKS_SMALL: return "rocks_small";
        default: return "stable";
    }
}

// Everything the scenario player needs to animate consequences, plus the
// intermediate quantities (kept for the manifest, so every number is
// auditable back to its inputs).
struct Behavior {
    double stand_mass_g = 0, total_mass_g = 0;
    double com_y = 0, com_z = 0;          // combined stand+phone CoM
    double margin_front = 0, margin_rear = 0;  // tip margins to base edges
    double phone_top_z = 0;               // height of phone top (tap point)
    double tap_ratio = 0;                 // tap_rock/crit — audit value (>1 = tap tips it)
    double tap_rock_deg = 0;              // rocking amplitude from the tap impulse
    double dist_rock_deg = 0;             // rocking amplitude from the jolt
    double wobble_decay = 0;              // damping (1/s) for the rock sine
    double crit_deg = 0;                  // rotation angle at which it tips
    bool   tips = false, slides = false;
    Outcome outcome = Outcome::STABLE;
};

// compute_behavior() — closed-form consequence rules from the SAME parameter
// state that built the geometry, plus mass properties measured from the mesh.
// Scaffolding constants are named and fixed here; frozen via the manifest.
inline Behavior compute_behavior(const StandParams& p, const VolumeCom& vc) {
    // A tap is a brief IMPULSE, not a sustained push: it injects rocking
    // amplitude; the stand tips only if that amplitude reaches the critical
    // angle (or if it is statically unstable to begin with).
    constexpr double TAP_ROCK_GAIN  = 300.0;  // deg per (top_z / (g·mm restoring))
    constexpr double JOLT_GAIN      = 1.4;    // table-disturbance amplitude gain
    constexpr double ROCK_LARGE_DEG = 8.0;    // class threshold
    constexpr double ROCK_SMALL_DEG = 3.0;    // class threshold
    const double deg = 180.0 / std::numbers::pi;

    Behavior b;
    const double th = p.tilt_deg / deg;  // tilt in radians

    // masses: stand from measured mesh volume; phone is a fixed prop
    b.stand_mass_g = vc.volume_mm3 * STAND_DENSITY_G_MM3;
    b.total_mass_g = b.stand_mass_g + PHONE_MASS_G;

    // phone pose: bottom edge just behind the lip, reclined at the support
    // angle; CoM at half its length along the slope
    const double phone_y0 = p.lip_t + 2.0;
    const double pc_y = phone_y0 + (PHONE_L / 2.0) * std::cos(th);
    const double pc_z = p.base_t + (PHONE_L / 2.0) * std::sin(th);
    b.phone_top_z = p.base_t + PHONE_L * std::sin(th);

    // combined center of mass (x = 0 by symmetry)
    b.com_y = (b.stand_mass_g * vc.com_y + PHONE_MASS_G * pc_y) / b.total_mass_g;
    b.com_z = (b.stand_mass_g * vc.com_z + PHONE_MASS_G * pc_z) / b.total_mass_g;

    // tip margins: horizontal distance from CoM to the base pivot edges.
    // A NEGATIVE margin means the combined CoM lies outside the base —
    // statically unstable: it falls over at rest (calibration-grade).
    b.margin_front = b.com_y;             // front edge at y = 0
    b.margin_rear  = p.base_d - b.com_y;  // rear edge at y = base_d
    const bool statically_unstable = b.margin_front <= 0.0 || b.margin_rear <= 0.0;
    const double min_margin = std::max(1e-6, std::min(b.margin_front, b.margin_rear));

    // critical rotation: past this angle the CoM crosses the pivot -> falls
    b.crit_deg = statically_unstable ? 0.0 : std::atan2(min_margin, b.com_z) * deg;

    // tap impulse at the phone top: injected rock amplitude grows with the
    // lever arm (top height) and shrinks with the restoring moment
    b.tap_rock_deg = std::min(20.0, TAP_ROCK_GAIN * b.phone_top_z /
                                        std::max(1e-6, b.total_mass_g * b.margin_rear));
    b.tap_ratio = statically_unstable ? 99.0 : b.tap_rock_deg / std::max(1e-6, b.crit_deg);

    // table jolt: rocking amplitude grows with CoM height over margin
    b.dist_rock_deg = std::min(15.0, JOLT_GAIN * b.com_z / min_margin);

    // damping: bigger contact footprint + thicker base damp faster
    b.wobble_decay = std::clamp(0.5 + (p.base_w * p.base_d) * 3.0e-4 + p.base_t * 0.15,
                                0.5, 8.0);

    // phone slides out if the lip is too small for how reclined the stand is
    b.slides = p.lip_h < (2.0 + 16.0 * std::cos(th));

    // classify: statically unstable, or any rock reaching the critical angle
    const double amp = std::max(b.tap_rock_deg, b.dist_rock_deg);
    b.tips = statically_unstable || (amp >= b.crit_deg);
    b.outcome = b.tips              ? Outcome::TIPS
                : (amp >= ROCK_LARGE_DEG) ? Outcome::ROCKS_LARGE
                : (amp >= ROCK_SMALL_DEG) ? Outcome::ROCKS_SMALL
                                          : Outcome::STABLE;
    return b;
}

// -------------------------------------------------------------------- STL --
// write_binary_stl() — standard 80-byte-header binary STL from a MeshGL.
// Normals from the cross product (Manifold's output is consistently wound).
// This is the generator's audit trail: every variant is a real printable
// solid, not just screen graphics. Returns false on any I/O failure.
inline bool write_binary_stl(const std::string& path, const manifold::MeshGL& m) {
    std::ofstream f(path, std::ios::binary);
    if (!f) return false;
    char header[80] = "nexa q1_generator binary STL (mm)";
    f.write(header, 80);
    const uint32_t ntri = static_cast<uint32_t>(m.triVerts.size() / 3);
    f.write(reinterpret_cast<const char*>(&ntri), 4);
    const auto& P = m.vertProperties;
    const uint32_t np = m.numProp;
    for (size_t t = 0; t + 2 < m.triVerts.size(); t += 3) {
        float v[9];
        for (int k = 0; k < 3; ++k) {
            const uint32_t idx = m.triVerts[t + k];
            v[k * 3 + 0] = P[idx * np + 0];
            v[k * 3 + 1] = P[idx * np + 1];
            v[k * 3 + 2] = P[idx * np + 2];
        }
        const float ux = v[3] - v[0], uy = v[4] - v[1], uz = v[5] - v[2];
        const float wx = v[6] - v[0], wy = v[7] - v[1], wz = v[8] - v[2];
        float n[3] = {uy * wz - uz * wy, uz * wx - ux * wz, ux * wy - uy * wx};
        const float len = std::sqrt(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
        if (len > 1e-12f) { n[0] /= len; n[1] /= len; n[2] /= len; }
        f.write(reinterpret_cast<const char*>(n), 12);
        f.write(reinterpret_cast<const char*>(v), 36);
        const uint16_t attr = 0;
        f.write(reinterpret_cast<const char*>(&attr), 2);
    }
    return f.good();
}
