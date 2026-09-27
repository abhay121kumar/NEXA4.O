// nexa::foundation — units and dimensional quantities. Conversions are dimension-checked.
#pragma once
#include <cmath>
#include <map>
#include <stdexcept>
#include <string>

#include "nexa/foundation/errors.hpp"

namespace nexa::foundation {

enum class Unit {
  Dimensionless, Count,
  Metre, Millimetre, Centimetre, Kilometre,
  Kilogram, Gram,
  Second, Millisecond, Minute, Hour,
  Radian, Degree,
  Kelvin,
  Newton, Pascal,
  KilogramPerCubicMetre,
  MetrePerSecond, RadianPerSecond, DegreePerSecond
};

// exponents of the base dimensions
struct Dimension {
  int length = 0, mass = 0, time = 0, angle = 0, temperature = 0, count = 0;
  bool operator==(const Dimension&) const = default;
};

struct UnitInfo { const char* name; Dimension dim; double to_si; };

inline const UnitInfo& unitInfo(Unit u) {
  static const std::map<Unit, UnitInfo> table = {
    {Unit::Dimensionless, {"", {}, 1.0}},
    {Unit::Count, {"count", {0, 0, 0, 0, 0, 1}, 1.0}},
    {Unit::Metre, {"m", {1}, 1.0}}, {Unit::Millimetre, {"mm", {1}, 1e-3}}, {Unit::Centimetre, {"cm", {1}, 1e-2}}, {Unit::Kilometre, {"km", {1}, 1e3}},
    {Unit::Kilogram, {"kg", {0, 1}, 1.0}}, {Unit::Gram, {"g", {0, 1}, 1e-3}},
    {Unit::Second, {"s", {0, 0, 1}, 1.0}}, {Unit::Millisecond, {"ms", {0, 0, 1}, 1e-3}}, {Unit::Minute, {"min", {0, 0, 1}, 60.0}}, {Unit::Hour, {"h", {0, 0, 1}, 3600.0}},
    {Unit::Radian, {"rad", {0, 0, 0, 1}, 1.0}}, {Unit::Degree, {"deg", {0, 0, 0, 1}, 3.14159265358979323846 / 180.0}},
    {Unit::Kelvin, {"K", {0, 0, 0, 0, 1}, 1.0}},
    {Unit::Newton, {"N", {1, 1, -2}, 1.0}}, {Unit::Pascal, {"Pa", {-1, 1, -2}, 1.0}},
    {Unit::KilogramPerCubicMetre, {"kg/m3", {-3, 1}, 1.0}},
    {Unit::MetrePerSecond, {"m/s", {1, 0, -1}, 1.0}}, {Unit::RadianPerSecond, {"rad/s", {0, 0, -1, 1}, 1.0}}, {Unit::DegreePerSecond, {"deg/s", {0, 0, -1, 1}, 3.14159265358979323846 / 180.0}},
  };
  return table.at(u);
}

inline Dimension dimensionOf(Unit u) { return unitInfo(u).dim; }
inline std::string unitName(Unit u) { return unitInfo(u).name; }
inline Unit unitFromName(const std::string& s) {
  static const Unit all[] = {Unit::Dimensionless, Unit::Count, Unit::Metre, Unit::Millimetre, Unit::Centimetre, Unit::Kilometre, Unit::Kilogram, Unit::Gram,
                             Unit::Second, Unit::Millisecond, Unit::Minute, Unit::Hour, Unit::Radian, Unit::Degree, Unit::Kelvin, Unit::Newton, Unit::Pascal,
                             Unit::KilogramPerCubicMetre, Unit::MetrePerSecond, Unit::RadianPerSecond, Unit::DegreePerSecond};
  for (Unit u : all) if (unitInfo(u).name == s) return u;
  throw std::invalid_argument("unknown unit: " + s);
}

struct Quantity {
  double value = 0.0;
  Unit unit = Unit::Dimensionless;
  double si() const { return value * unitInfo(unit).to_si; }
  Result<Quantity> to(Unit target) const {
    if (dimensionOf(unit) != dimensionOf(target)) return Result<Quantity>::failure("UNIT_DIMENSION_MISMATCH", unitName(unit) + " -> " + unitName(target));
    return Result<Quantity>::success(Quantity{si() / unitInfo(target).to_si, target});
  }
  bool operator==(const Quantity&) const = default;
};

inline Quantity metres(double v) { return {v, Unit::Metre}; }
inline Quantity millimetres(double v) { return {v, Unit::Millimetre}; }
inline Quantity degrees(double v) { return {v, Unit::Degree}; }
inline Quantity radians(double v) { return {v, Unit::Radian}; }
inline Quantity seconds(double v) { return {v, Unit::Second}; }
inline Quantity kilograms(double v) { return {v, Unit::Kilogram}; }

}  // namespace nexa::foundation
