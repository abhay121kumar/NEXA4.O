// Protocol v4: pass B3 asked as two documents instead of one.
//
// Measured on the owner's run of 2026-09-20 (builds/runs/20260920-213648/transcripts/005-*.json): B3 was given a
// ceiling of 1260 tokens and its call was still generating after 305.8 s - two thirds of the whole run in one pass,
// with nothing on screen until it landed.
//
// The split is only worth having if it costs nothing in meaning. These checks hold the two halves to that: together
// they must ask for exactly what the single document asked for, each field must keep the definition it had, and -
// the real hazard - reading the second document must not erase what the first one established.
#include "../support/harness.hpp"
#include "nexa/knowledge/contracts.hpp"
#include "nexa/knowledge/graph.hpp"

using namespace nexa::knowledge;
using nexa::foundation::Json;

/** Four parts, one of each kind that matters to construction. */
static PhysicalGraph FourParts() {
  PhysicalGraph g;
  g.subject = "home";
  g.systems = {{"structure", "Structure", ""}};
  for (const char* id : {"wall", "bedroom", "ground_floor", "door"}) {
    PhysicalPart p;
    p.id = id;
    p.name = id;
    p.system = "structure";
    g.parts.push_back(p);
  }
  return g;
}

static bool Has(const Json& schema, const char* key) {
  return schema.contains("properties") && schema["properties"].contains(key);
}

int main(int argc, char** argv) {
  nexa::test::Harness h;
  const PhysicalGraph g = FourParts();
  const Json sizes = contracts::sizesSchema(g);
  const Json materials = contracts::materialsSchema(g);
  const Json whole = contracts::dimensionsSchema(g);

  // ---- the two halves divide the one document, with nothing dropped and nothing asked twice
  {
    const char* sizeFields[] = {"dimensions", "roles", "precision"};
    const char* matFields[] = {"materials", "shapes", "material_behaviours", "uncertainties"};
    bool split_is_clean = true;
    for (const char* k : sizeFields) split_is_clean = split_is_clean && Has(sizes, k) && !Has(materials, k);
    for (const char* k : matFields) split_is_clean = split_is_clean && Has(materials, k) && !Has(sizes, k);
    h.check("the_two_halves_divide_the_fields_between_them", split_is_clean);

    std::size_t together = sizes["properties"].size() + materials["properties"].size();
    h.check("together_they_ask_for_everything_the_one_document_asked_for", together == whole["properties"].size(),
            std::to_string(together) + " vs " + std::to_string(whole["properties"].size()));
  }

  // ---- every field keeps the definition it had: the split changes WHEN a field is asked for, never what it means
  {
    bool identical = true;
    for (const char* k : {"dimensions", "roles", "precision"}) identical = identical && sizes["properties"][k] == whole["properties"][k];
    for (const char* k : {"material_behaviours", "uncertainties"}) identical = identical && materials["properties"][k] == whole["properties"][k];
    h.check("every_field_keeps_the_definition_it_had", identical);
    // materials and shapes differ in one way only, and deliberately: their ceiling
    h.check("only_the_material_and_shape_ceilings_changed",
            materials["properties"]["materials"]["items"] == whole["properties"]["materials"]["items"]
            && materials["properties"]["shapes"]["items"] == whole["properties"]["shapes"]["items"]);
    // withIds caps both lists to one entry per part, and did so for the single document too. The split inherits that
    // unchanged - it buys its time by asking for less at once, not by lowering any ceiling.
    h.check("one_material_and_one_shape_per_part_is_the_ceiling",
            materials["properties"]["materials"].value("maxItems", 0) == 4 && materials["properties"]["shapes"].value("maxItems", 0) == 4,
            std::to_string(materials["properties"]["materials"].value("maxItems", 0)));
    h.check("the_split_lowered_no_ceiling_the_one_document_had",
            materials["properties"]["materials"].value("maxItems", 0) == whole["properties"]["materials"].value("maxItems", 0)
            && materials["properties"]["shapes"].value("maxItems", 0) == whole["properties"]["shapes"].value("maxItems", 0)
            && sizes["properties"]["dimensions"].value("maxItems", 0) == whole["properties"]["dimensions"].value("maxItems", 0));
  }

  // ---- both halves enumerate the real part ids, so neither can invent one
  {
    const bool sizeIds = sizes["$defs"]["partId"]["enum"].size() == 4 && materials["$defs"]["partId"]["enum"].size() == 4;
    h.check("both_halves_enumerate_only_the_parts_that_exist", sizeIds);
    h.check("roles_are_required_for_every_part_by_id", sizes["properties"]["roles"]["required"].size() == 4);
    h.check("material_behaviours_are_required_for_every_part_by_id", materials["properties"]["material_behaviours"]["required"].size() == 4);
  }

  // ---- the hazard: the second document must not erase what the first established
  {
    PhysicalGraph built = FourParts();
    const Json first = Json::parse(R"({"dimensions":[{"part":"wall","measure":"length","value":8,"unit":"m","provenance":"estimated"},
                                       {"part":"bedroom","measure":"width","value":3.5,"unit":"m","provenance":"estimated"}],
                                       "roles":{"wall":"structural_element","bedroom":"space","ground_floor":"level","door":"opening"},
                                       "precision":"coarse"})");
    auto a = readDimensions(first, built);
    h.check("the_first_half_lands", a.ok, a.problems.empty() ? "" : a.problems.front());
    h.check("the_first_half_gives_every_part_its_role",
            built.part("bedroom")->role == PartRole::Space && built.part("ground_floor")->role == PartRole::Level
            && built.part("door")->role == PartRole::Opening && built.part("wall")->role == PartRole::StructuralElement);
    h.check("the_first_half_gives_the_sizes", built.dimensions.size() == 2);

    const Json second = Json::parse(R"({"materials":[{"part":"wall","material":"brick"}],
                                        "shapes":[{"part":"wall","shape":"box"},{"part":"door","shape":"plate"}],
                                        "material_behaviours":{"wall":"rigid","bedroom":"unknown","ground_floor":"rigid","door":"rigid"},
                                        "uncertainties":["what the roof is made of"]})");
    auto b = readDimensions(second, built);
    h.check("the_second_half_lands", b.ok, b.problems.empty() ? "" : b.problems.front());

    // this is the regression: readDimensions cleared the sizes unconditionally, so the second half wiped the first
    h.check("the_second_half_does_not_erase_the_sizes", built.dimensions.size() == 2, std::to_string(built.dimensions.size()));
    h.check("the_second_half_does_not_erase_the_roles",
            built.part("bedroom")->role == PartRole::Space && built.part("ground_floor")->role == PartRole::Level);
    h.check("the_second_half_does_not_erase_the_precision", built.precision == Precision::Coarse, std::to_string(static_cast<int>(built.precision)));
    h.check("the_second_half_adds_what_it_was_asked_for",
            built.part("wall")->material == "brick" && built.part("wall")->shape == Shape::Box && built.uncertainties.size() == 1);
  }

  // ---- and a part left out of the second half keeps everything the first half gave it
  {
    PhysicalGraph built = FourParts();
    readDimensions(Json::parse(R"({"dimensions":[{"part":"bedroom","measure":"length","value":4,"unit":"m","provenance":"estimated"}],
                                   "roles":{"wall":"structural_element","bedroom":"space","ground_floor":"level","door":"opening"},
                                   "precision":"coarse"})"), built);
    readDimensions(Json::parse(R"({"materials":[{"part":"wall","material":"brick"}],"shapes":[],
                                   "material_behaviours":{"wall":"rigid","bedroom":"unknown","ground_floor":"rigid","door":"rigid"},
                                   "uncertainties":[]})"), built);
    h.check("a_room_the_materials_pass_ignored_keeps_its_role_and_its_size",
            built.part("bedroom")->role == PartRole::Space && built.dimensions.size() == 1);
  }

  h.check("the_protocol_says_which_version_produced_this", std::string(contracts::kModelProtocolVersion) == "v4-split-b3",
          contracts::kModelProtocolVersion);
  return h.finish(argc > 1 ? argv[1] : "protocol-v4-result.json");
}
