// The space layout: the capability whose absence refused every request that named rooms.
//
// Until this existed, `spatial.space-layout/v1` was demanded by the planner (planning_service.hpp) the moment any
// part had the role Space, and no provider in the repository supplied it. The owner's prompt of 2026-09-20 - a home
// with bedrooms, a kitchen and bathrooms - could not have been built whatever the model answered.
//
// These checks are held against the finished layout, not against the algorithm that made it: containment,
// non-overlap, exact requested quantities, a way into every space, and an honest refusal when the footprint cannot
// hold what was asked for. Nothing here is specific to dwellings; the same checks hold for wards or workshops.
#include "../support/harness.hpp"
#include "nexa/creation/procedural/space_layout.hpp"

using nexa::creation::layoutSpaces;
using nexa::creation::LayoutOptions;
using nexa::planning::Footprint;
using nexa::planning::Level;
using nexa::planning::RequestedSpace;

static std::vector<Level> Storeys(int how_many) {
  std::vector<Level> levels;
  for (int i = 0; i < how_many; ++i) {
    Level l;
    l.part_id = "level_" + std::to_string(i);
    l.name = i == 0 ? "Ground Floor" : "Floor " + std::to_string(i);
    l.index = i;
    l.elevation_m = i * 2.9;
    levels.push_back(l);
  }
  return levels;
}

static RequestedSpace Space(const std::string& id, int quantity, double min_area = 0.0, int level = -1) {
  RequestedSpace s;
  s.part_id = id;
  s.name = id;
  s.quantity = quantity;
  s.min_area_m2 = min_area;
  s.level = level;
  return s;
}

/** The owner's request of 2026-09-20, in metres: 45 by 60 feet is about 13.7 by 18.3 m. */
static std::vector<RequestedSpace> OwnersProgramme() {
  return {Space("bedroom", 3), Space("kitchen", 1), Space("bathroom", 3), Space("store_room", 1)};
}

int main(int argc, char** argv) {
  nexa::test::Harness h;
  const Footprint plot{13.7, 18.3};

  // ---- the request that used to be refused outright
  {
    const auto programme = OwnersProgramme();
    const auto layout = layoutSpaces(programme, Storeys(3), plot, 0.25);
    h.check("the_owners_programme_is_laid_out", layout.complete());
    h.check("every_requested_space_gets_a_region", layout.regions.size() == 8);
    h.check("three_bedrooms_means_three_regions", layout.regionsFor("bedroom") == 3);
    h.check("three_bathrooms_means_three_regions", layout.regionsFor("bathroom") == 3);
    h.check("one_kitchen_means_one_region", layout.regionsFor("kitchen") == 1);
    h.check("one_store_room_means_one_region", layout.regionsFor("store_room") == 1);
    h.check("every_region_has_a_door", layout.doors.size() == layout.regions.size());
    h.check("every_region_has_floor_area", [&] {
      for (const auto& r : layout.regions) if (r.area_m2() <= 0.5) return false;
      return true;
    }());
    h.check("no_two_regions_share_floor_space", [&] {
      for (std::size_t i = 0; i < layout.regions.size(); ++i)
        for (std::size_t k = i + 1; k < layout.regions.size(); ++k)
          if (layout.regions[i].overlaps(layout.regions[k])) return false;
      return true;
    }());
    h.check("every_region_is_inside_the_envelope", [&] {
      const double hx = plot.x_m / 2 - 0.25, hy = plot.y_m / 2 - 0.25;
      for (const auto& r : layout.regions) if (!r.within(-hx, -hy, hx, hy)) return false;
      return true;
    }());
    h.check("spreading_spaces_over_storeys_is_recorded_as_an_assumption", !layout.assumptions.empty());
    h.check("partitions_were_built_for_the_spaces", layout.partitions.size() >= layout.regions.size());
  }

  // ---- the same request, but the person said which storey each space is on
  {
    std::vector<RequestedSpace> programme{Space("kitchen", 1, 0.0, 0), Space("bedroom", 3, 0.0, 1), Space("bathroom", 2, 0.0, 1)};
    const auto layout = layoutSpaces(programme, Storeys(2), plot, 0.25);
    h.check("stated_storeys_are_honoured", layout.complete());
    h.check("the_kitchen_stays_on_the_ground_floor", layout.regionsOnLevel(0) == 1);
    h.check("the_bedrooms_and_bathrooms_stay_upstairs", layout.regionsOnLevel(1) == 5);
    h.check("nothing_is_assumed_when_every_storey_was_stated", layout.assumptions.empty());
  }

  // ---- a footprint that cannot hold what was asked for must say so, not shrink the rooms silently
  {
    const auto layout = layoutSpaces(OwnersProgramme(), Storeys(1), Footprint{4.0, 4.0}, 0.25);
    h.check("an_impossible_footprint_is_refused", !layout.complete());
    h.check("an_impossible_footprint_says_why", !layout.unresolved.empty());
    h.check("an_impossible_footprint_invents_no_rooms", layout.regions.size() < 8);
  }

  // ---- a space asked for an area the storey cannot give
  {
    std::vector<RequestedSpace> programme{Space("hall", 1, 5000.0)};
    const auto layout = layoutSpaces(programme, Storeys(1), plot, 0.25);
    h.check("an_area_that_does_not_fit_is_refused", !layout.complete());
    h.check("an_area_that_does_not_fit_names_the_space", [&] {
      for (const auto& u : layout.unresolved) if (u.find("hall") != std::string::npos) return true;
      return false;
    }());
  }

  // ---- areas that do fit are respected
  {
    std::vector<RequestedSpace> programme{Space("ward", 2, 20.0, 0), Space("office", 1, 8.0, 0)};
    const auto layout = layoutSpaces(programme, Storeys(1), plot, 0.25);
    h.check("requested_areas_are_met", layout.complete());
    h.check("each_space_gets_at_least_the_area_it_asked_for", [&] {
      for (const auto& r : layout.regions) {
        const double want = r.part_id == "ward" ? 20.0 : 8.0;
        if (r.area_m2() + 1e-6 < want) return false;
      }
      return true;
    }());
  }

  // ---- nothing to lay out, and nothing to lay it on
  {
    h.check("an_empty_programme_produces_nothing", layoutSpaces({}, Storeys(2), plot, 0.25).regions.empty());
    const auto no_levels = layoutSpaces(OwnersProgramme(), {}, plot, 0.25);
    h.check("no_storey_is_refused_not_ignored", !no_levels.complete() && !no_levels.unresolved.empty());
  }

  // ---- the same request must give the same building every time
  {
    const auto a = layoutSpaces(OwnersProgramme(), Storeys(3), plot, 0.25);
    const auto b = layoutSpaces(OwnersProgramme(), Storeys(3), plot, 0.25);
    h.check("the_layout_is_deterministic", a.toJson() == b.toJson());
  }

  // ---- storeys change the layout, and the count of spaces never changes with them
  {
    const auto two = layoutSpaces(OwnersProgramme(), Storeys(2), plot, 0.25);
    const auto three = layoutSpaces(OwnersProgramme(), Storeys(3), plot, 0.25);
    h.check("two_storeys_and_three_storeys_lay_out_differently", two.toJson() != three.toJson());
    h.check("the_number_of_spaces_does_not_depend_on_the_number_of_storeys", two.regions.size() == three.regions.size());
  }

  // ---- adjacency is read off the result, so it must agree with itself
  {
    const auto layout = layoutSpaces(OwnersProgramme(), Storeys(1), Footprint{20.0, 26.0}, 0.25);
    h.check("a_single_storey_can_hold_the_whole_programme", layout.complete());
    h.check("adjacency_is_symmetric", [&] {
      for (const auto& r : layout.regions)
        for (const auto& other_id : r.adjacent) {
          bool back = false;
          for (const auto& o : layout.regions)
            if (o.id == other_id) for (const auto& mine : o.adjacent) if (mine == r.id) back = true;
          if (!back) return false;
        }
      return true;
    }());
    h.check("neighbours_were_actually_found", [&] {
      for (const auto& r : layout.regions) if (!r.adjacent.empty()) return true;
      return false;
    }());
  }

  return h.finish(argc > 1 ? argv[1] : "space-layout-result.json");
}
