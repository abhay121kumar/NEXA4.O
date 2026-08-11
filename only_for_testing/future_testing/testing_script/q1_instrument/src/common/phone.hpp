#pragma once
// ---------------------------------------------------------------------------
// phone.hpp — the fixed phone prop, shared by the geometry/behavior core
// (q1_generator, via stand.hpp) and the live free-view scene reconstruction
// (q1_session). One source of truth: the phone the person sees in the
// artifacts and the phone in the free-view scene are the same numbers.
// ---------------------------------------------------------------------------

constexpr double PHONE_L = 147.0;      // length, mm
constexpr double PHONE_W = 71.0;       // width, mm
constexpr double PHONE_T = 8.0;        // thickness, mm
constexpr double PHONE_MASS_G = 190.0; // mass, g
