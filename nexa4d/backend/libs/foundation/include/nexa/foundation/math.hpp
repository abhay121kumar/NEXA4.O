// nexa::foundation — vectors, rotations, transforms and frames. Rotation is stored as Euler degrees
// (x, then y, then z) for lossless serialization; composition goes through quaternions.
#pragma once
#include <cmath>

namespace nexa::foundation {

inline constexpr double kPi = 3.14159265358979323846;
inline double deg2rad(double d) { return d * kPi / 180.0; }
inline double rad2deg(double r) { return r * 180.0 / kPi; }

struct Vec3 {
  double x = 0.0, y = 0.0, z = 0.0;
  Vec3 operator+(const Vec3& o) const { return {x + o.x, y + o.y, z + o.z}; }
  Vec3 operator-(const Vec3& o) const { return {x - o.x, y - o.y, z - o.z}; }
  Vec3 operator*(double s) const { return {x * s, y * s, z * s}; }
  Vec3 operator-() const { return {-x, -y, -z}; }
  Vec3 hadamard(const Vec3& o) const { return {x * o.x, y * o.y, z * o.z}; }
  double dot(const Vec3& o) const { return x * o.x + y * o.y + z * o.z; }
  Vec3 cross(const Vec3& o) const { return {y * o.z - z * o.y, z * o.x - x * o.z, x * o.y - y * o.x}; }
  double length() const { return std::sqrt(dot(*this)); }
  bool operator==(const Vec3&) const = default;
};

inline bool approx(double a, double b, double eps = 1e-9) { return std::fabs(a - b) <= eps; }
inline bool approx(const Vec3& a, const Vec3& b, double eps = 1e-9) { return approx(a.x, b.x, eps) && approx(a.y, b.y, eps) && approx(a.z, b.z, eps); }

struct Quat {
  double w = 1.0, x = 0.0, y = 0.0, z = 0.0;
  static Quat identity() { return {}; }
  static Quat fromAxisAngle(Vec3 axis, double rad) {
    double n = axis.length(); if (n == 0.0) return identity();
    axis = axis * (1.0 / n); double s = std::sin(rad / 2.0);
    return {std::cos(rad / 2.0), axis.x * s, axis.y * s, axis.z * s};
  }
  // rotate about x, then y, then z (world axes): q = qz * qy * qx
  static Quat fromEulerDeg(const Vec3& deg) {
    Quat qx = fromAxisAngle({1, 0, 0}, deg2rad(deg.x)), qy = fromAxisAngle({0, 1, 0}, deg2rad(deg.y)), qz = fromAxisAngle({0, 0, 1}, deg2rad(deg.z));
    return (qz * qy) * qx;
  }
  Quat operator*(const Quat& o) const {
    return {w * o.w - x * o.x - y * o.y - z * o.z,
            w * o.x + x * o.w + y * o.z - z * o.y,
            w * o.y - x * o.z + y * o.w + z * o.x,
            w * o.z + x * o.y - y * o.x + z * o.w};
  }
  Quat conjugate() const { return {w, -x, -y, -z}; }
  Quat normalized() const { double n = std::sqrt(w * w + x * x + y * y + z * z); return n == 0.0 ? identity() : Quat{w / n, x / n, y / n, z / n}; }
  Vec3 rotate(const Vec3& v) const {
    Quat p{0.0, v.x, v.y, v.z};
    Quat r = (*this * p) * conjugate();
    return {r.x, r.y, r.z};
  }
  // inverse of fromEulerDeg (ZYX extraction)
  Vec3 toEulerDeg() const {
    Quat q = normalized();
    double sinr_cosp = 2.0 * (q.w * q.x + q.y * q.z), cosr_cosp = 1.0 - 2.0 * (q.x * q.x + q.y * q.y);
    double roll = std::atan2(sinr_cosp, cosr_cosp);
    double sinp = 2.0 * (q.w * q.y - q.z * q.x);
    double pitch = std::fabs(sinp) >= 1.0 ? std::copysign(kPi / 2.0, sinp) : std::asin(sinp);
    double siny_cosp = 2.0 * (q.w * q.z + q.x * q.y), cosy_cosp = 1.0 - 2.0 * (q.y * q.y + q.z * q.z);
    double yaw = std::atan2(siny_cosp, cosy_cosp);
    return {rad2deg(roll), rad2deg(pitch), rad2deg(yaw)};
  }
};

// position, Euler rotation in degrees, scale. apply(p) = position + R * (scale ⊙ p)
struct Transform {
  Vec3 position{};
  Vec3 rotation_deg{};
  Vec3 scale{1.0, 1.0, 1.0};

  static Transform identity() { return {}; }
  Quat rotationQuat() const { return Quat::fromEulerDeg(rotation_deg); }
  Vec3 apply(const Vec3& p) const { return position + rotationQuat().rotate(p.hadamard(scale)); }
  // this ∘ child: the child's frame expressed in this frame's parent
  Transform compose(const Transform& child) const {
    Transform out;
    out.position = apply(child.position);
    out.rotation_deg = (rotationQuat() * child.rotationQuat()).toEulerDeg();
    out.scale = scale.hadamard(child.scale);
    return out;
  }
  // exact for uniform scale; documented limitation for non-uniform scale
  Transform inverse() const {
    Transform inv;
    Quat rc = rotationQuat().conjugate();
    inv.scale = {1.0 / scale.x, 1.0 / scale.y, 1.0 / scale.z};
    inv.rotation_deg = rc.toEulerDeg();
    inv.position = -(rc.rotate(position).hadamard(inv.scale));
    return inv;
  }
  bool operator==(const Transform&) const = default;
};

}  // namespace nexa::foundation
