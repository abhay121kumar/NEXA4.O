// Phase 1A unit tests - foundation (written before the implementation; assertions are frozen).
// Usage: foundation_tests.exe <result.json>
#include "nexa/foundation/ids.hpp"
#include "nexa/foundation/errors.hpp"
#include "nexa/foundation/units.hpp"
#include "nexa/foundation/math.hpp"
#include "nexa/foundation/serialization.hpp"
#include "nexa/foundation/properties.hpp"
#include "../support/harness.hpp"
#include <cmath>

using namespace nexa::foundation;

int main(int argc, char** argv) {
  nexa::test::Harness H;
  const std::string result = argc > 1 ? argv[1] : "foundation-result.json";

  // ---- ids: monotonic, never reused
  { IdGenerator g; Id a = g.allocate(), b = g.allocate(); H.check("ids.monotonic_never_reused", a == 1 && b == 2 && g.allocate() == 3 && a != kNoId); }

  // ---- errors: Result carries value or error, never both
  { auto ok = Result<int>::success(7); auto bad = Result<int>::failure("E_X", "why");
    H.check("errors.result_ok_and_failure", ok.ok() && ok.value() == 7 && !bad.ok() && bad.error().code == "E_X" && bad.error().detail == "why"); }

  // ---- units: dimensions and conversions
  { Quantity mm = millimetres(1500.0); auto m = mm.to(Unit::Metre);
    H.check("units.mm_to_m", m.ok() && std::fabs(m.value().value - 1.5) < 1e-12 && m.value().unit == Unit::Metre);
    auto deg = degrees(180.0).to(Unit::Radian);
    H.check("units.deg_to_rad", deg.ok() && std::fabs(deg.value().value - 3.14159265358979) < 1e-9);
    auto bad = metres(1.0).to(Unit::Kilogram);
    H.check("units.dimension_mismatch_rejected", !bad.ok() && bad.error().code == "UNIT_DIMENSION_MISMATCH");
    H.check("units.si_of_gram", std::fabs(Quantity{250.0, Unit::Gram}.si() - 0.25) < 1e-12);
    H.check("units.name_round_trip", unitFromName(unitName(Unit::KilogramPerCubicMetre)) == Unit::KilogramPerCubicMetre && unitFromName(unitName(Unit::Millisecond)) == Unit::Millisecond);
    H.control("units.control_wrong_conversion_detected", !(std::fabs(millimetres(1500.0).to(Unit::Metre).value().value - 15.0) < 1e-12)); }

  // ---- math: frames compose and round-trip
  { Transform parent; parent.position = {1, 2, 3}; parent.rotation_deg = {0, 0, 90}; parent.scale = {1, 1, 1};
    Transform child; child.position = {1, 0, 0};
    Transform world = parent.compose(child);
    // child's origin at (1,0,0) rotated 90deg about z -> (0,1,0), then translated -> (1,3,3)
    H.check("math.compose_rotates_then_translates", approx(world.position, Vec3{1, 3, 3}, 1e-9), "got " + std::to_string(world.position.x) + "," + std::to_string(world.position.y) + "," + std::to_string(world.position.z));
    Vec3 p = parent.apply(Vec3{1, 0, 0});
    H.check("math.apply_point", approx(p, Vec3{1, 3, 3}, 1e-9));
    Quat q = Quat::fromEulerDeg({10, 20, 30}); Vec3 v{0.3, -0.2, 0.9}; Vec3 r = q.rotate(v); Vec3 back = q.conjugate().rotate(r);
    H.check("math.quat_rotate_inverse_round_trip", approx(back, v, 1e-9));
    H.check("math.quat_preserves_length", std::fabs(r.length() - v.length()) < 1e-9);
    Transform inv = parent.inverse(); Vec3 pp = inv.apply(parent.apply(v));
    H.check("math.transform_inverse_round_trip", approx(pp, v, 1e-9));
    H.control("math.control_wrong_compose_detected", !approx(world.position, Vec3{2, 2, 3}, 1e-9)); }

  // ---- serialization: canonical dump is key-order independent and value sensitive
  { Json a = Json::parse(R"({"b":1,"a":{"z":2,"y":[1,2]}})"); Json b = Json::parse(R"({"a":{"y":[1,2],"z":2},"b":1})");
    H.check("serialization.canonical_key_order_independent", canonicalDump(a) == canonicalDump(b));
    Json c = Json::parse(R"({"a":{"y":[1,2],"z":3},"b":1})");
    H.check("serialization.canonical_value_sensitive", canonicalDump(a) != canonicalDump(c));
    H.check("serialization.fnv1a_deterministic_and_sensitive", fnv1a64("abc") == fnv1a64("abc") && fnv1a64("abc") != fnv1a64("abd"));
    Json t = transformToJson(Transform{{1, 2, 3}, {4, 5, 6}, {1, 1, 1}}); Transform tt = transformFromJson(t);
    H.check("serialization.transform_round_trip", approx(tt.position, Vec3{1, 2, 3}, 0) && approx(tt.rotation_deg, Vec3{4, 5, 6}, 0)); }

  // ---- properties: typed bag, tagged JSON, unknown-typed payload preserved
  { PropertyBag bag;
    bag.set("count", std::int64_t{3}); bag.set("height", metres(0.68)); bag.set("label", std::string("x")); bag.set("dir", Vec3{0, 0, 1});
    bag.set("refs", std::vector<Id>{1, 2, 3}); bag.set("future", Json::parse(R"({"anything":[1,{"k":"v"}]})"));
    H.check("properties.typed_get", bag.get<std::int64_t>("count") && *bag.get<std::int64_t>("count") == 3 && bag.get<Quantity>("height") && bag.get<Quantity>("height")->unit == Unit::Metre && bag.get<double>("count") == nullptr);
    Json j = bag.toJson(); PropertyBag back = PropertyBag::fromJson(j);
    H.check("properties.json_round_trip_identical", canonicalDump(back.toJson()) == canonicalDump(j));
    H.check("properties.tags", propertyTag(Property{std::int64_t{1}}) == "int" && propertyTag(Property{metres(1)}) == "quantity" && propertyTag(Property{Json::object()}) == "json");
    H.check("properties.unknown_json_payload_preserved", back.get<Json>("future") && canonicalDump(*back.get<Json>("future")) == canonicalDump(Json::parse(R"({"anything":[1,{"k":"v"}]})")));
    H.control("properties.control_tampered_json_differs", canonicalDump(PropertyBag::fromJson(Json::parse(R"({"count":{"t":"int","v":4}})")).toJson()) != canonicalDump(PropertyBag::fromJson(Json::parse(R"({"count":{"t":"int","v":3}})")).toJson())); }

  return H.finish(result);
}
