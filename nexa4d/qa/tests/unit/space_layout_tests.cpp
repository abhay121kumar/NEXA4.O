// The space layout: the capability whose absence refused every request that named rooms.
//
// Until this existed, `spatial.space-layout/v1` was demanded by the planner (planning_service.hpp) the moment any
// part had the role Space, and no provider in the repository supplied it. The owner's prompt of 2026-09-20 - a home
// with bedrooms, a kitchen and bathrooms - could not have been built whatever the model answered.
//
// These checks are held against the finished layout, not against the algorithm that made it: containment,
// non-overlap, exact requested quantities, a way into every space, and an honest refusal when the footprint cannot
// hold what was asked for. Nothing here is specific to dwellings; the same checks hold for wards or workshops.
#include <cmath>
#include <set>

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

  // ---- a space inside another (2026-10-30, the owner's direction of 12:10 and the run of 08:30: "add bathroom in the
  //      bedroom" was said as done while the room stood off the corridor). Any kind of space: the ids here are a test's.
  auto inside = [](RequestedSpace s, const std::string& host) { s.inside_of = host; s.inside_name = host; s.inside_by = "user_stated"; return s; };
  auto regionOf = [](const nexa::planning::LayoutPlan& l, const std::string& id) -> const nexa::planning::SpaceRegion* {
    for (const auto& r : l.regions) if (r.id == id) return &r;
    return nullptr;
  };
  {
    const std::vector<RequestedSpace> programme{Space("chamber", 1, 0.0, 0), inside(Space("closet", 1), "chamber")};
    const auto layout = layoutSpaces(programme, Storeys(1), plot, 0.25);
    const auto* host = regionOf(layout, "chamber#1");
    const auto* in = regionOf(layout, "closet#1");
    h.check("C1_a_space_inside_another_is_laid_out", layout.complete(), layout.unresolved.empty() ? "" : layout.unresolved.front());
    h.check("C1_it_is_carved_from_its_host", in && in->inside == "chamber#1" && nexa::planning::checkContained(layout, programme).empty());
    h.check("C1_it_lies_within_its_host", host && in && in->within(host->x0, host->y0, host->x1, host->y1));
    h.check("C1_it_is_as_big_as_a_room_needs_not_as_long_as_its_host", in && host && in->area_m2() <= 1.8 * 1.8 + 1e-9 && layout.netArea(*host) + in->area_m2() <= host->area_m2() + 1e-9,
            in ? std::to_string(in->width_m()) + " by " + std::to_string(in->depth_m()) : std::string("missing"));
    h.check("C1_its_way_in_is_a_partition_on_that_edge_and_not_the_corridor", [&] {
      if (!in || !host) return false;
      for (const auto& w : layout.partitions) if (w.id == in->access_wall_id) return w.id != host->access_wall_id && w.part_id == in->id;
      return false;
    }());
    h.check("C1_it_reaches_the_outer_side_of_the_level", [&] {
      if (!in) return false;
      const double hx = plot.x_m / 2 - 0.25, hy = plot.y_m / 2 - 0.25, e = 1e-9;
      return std::fabs(in->x0 + hx) < e || std::fabs(in->x1 - hx) < e || std::fabs(in->y0 + hy) < e || std::fabs(in->y1 - hy) < e;
    }());
    h.check("C1_the_host_keeps_its_way_in_from_the_corridor", host && !host->access_wall_id.empty() && host->inside.empty());
    h.check("C1_both_have_exactly_one_way_in", layout.doors.size() == 2);
  }
  {
    const std::vector<RequestedSpace> programme{Space("chamber", 3, 0.0, 0), inside(Space("closet", 3), "chamber")};
    const auto layout = layoutSpaces(programme, Storeys(1), Footprint{20.0, 26.0}, 0.25);
    std::set<std::string> hosts;
    for (const auto& r : layout.regions) if (r.part_id == "closet") hosts.insert(r.inside);
    h.check("C2_three_inside_three_go_one_in_each", layout.complete() && hosts.size() == 3 && hosts.count("chamber#1") && hosts.count("chamber#2") && hosts.count("chamber#3"));
  }
  {
    const std::vector<RequestedSpace> programme{Space("chamber", 1, 9.5, 0), inside(Space("closet", 1, 2.8), "chamber")};
    const auto layout = layoutSpaces(programme, Storeys(1), plot, 0.25);
    const auto* host = regionOf(layout, "chamber#1");
    const auto* in = regionOf(layout, "closet#1");
    h.check("C3_the_host_keeps_its_own_area_and_the_inner_space_gets_its_own", layout.complete() && host && in && layout.netArea(*host) + 1e-9 >= 9.5 && in->area_m2() + 1e-9 >= 2.8,
            host && in ? std::to_string(layout.netArea(*host)) + " / " + std::to_string(in->area_m2()) : std::string("missing"));
  }
  {
    // a level too shallow to hold a space inside another: refused in words, nothing drawn smaller
    const std::vector<RequestedSpace> programme{Space("chamber", 1, 0.0, 0), inside(Space("closet", 1), "chamber")};
    const auto layout = layoutSpaces(programme, Storeys(1), Footprint{6.0, 6.0}, 0.25);
    h.check("C4_a_space_that_cannot_fit_inside_is_refused_in_words", !layout.complete() && [&] {
      for (const auto& u : layout.unresolved) if (u.find("chamber") != std::string::npos && u.find("closet") != std::string::npos) return true;
      return false;
    }(), layout.unresolved.empty() ? "" : layout.unresolved.front());
  }
  {
    // control: the same two spaces, nobody said one is inside the other - both off the corridor, as before
    const std::vector<RequestedSpace> programme{Space("chamber", 1, 0.0, 0), Space("closet", 1, 0.0, 0)};
    const auto layout = layoutSpaces(programme, Storeys(1), plot, 0.25);
    const auto* in = regionOf(layout, "closet#1");
    h.check("C5_without_inside_a_space_stands_off_the_corridor", layout.complete() && in && in->inside.empty());
  }
  {
    const std::vector<RequestedSpace> programme{Space("chamber", 1, 0.0, 0), inside(Space("closet", 1), "chamber"), inside(Space("shelf", 1), "closet")};
    const auto layout = layoutSpaces(programme, Storeys(1), plot, 0.25);
    h.check("C6_a_space_inside_a_space_inside_another_is_refused_in_words", !layout.complete() && [&] {
      for (const auto& u : layout.unresolved) if (u.find("shelf") != std::string::npos) return true;
      return false;
    }());
    const auto again = layoutSpaces({Space("chamber", 1, 0.0, 0), inside(Space("closet", 1), "chamber")}, Storeys(1), plot, 0.25);
    h.check("C7_carving_is_deterministic", again.toJson() == layoutSpaces({Space("chamber", 1, 0.0, 0), inside(Space("closet", 1), "chamber")}, Storeys(1), plot, 0.25).toJson());
  }

  // ---- R (2026-11-07, the owner's run of 17:15: every room laid out as big as every other, a bathroom as big as a
  //      bedroom): rooms nobody sized share their floor by what each is for - a weight from the least area of its use - and
  //      a size someone gave still wins. The 30 by 40 feet plot of the owner's brief (9.14 m by 12.19 m), one floor
  {
    const Footprint owners{9.14, 12.19};
    const std::vector<RequestedSpace> programme{Space("bedroom_1", 1, 0.0, 0), Space("bedroom_2", 1, 0.0, 0), Space("bedroom_3", 1, 0.0, 0), Space("bathroom_3", 1, 0.0, 0)};
    const auto layout = layoutSpaces(programme, Storeys(1), owners, 0.25);
    double smallestBedroom = 1e9, bathroom = 0.0;
    for (const auto& r : layout.regions) { if (r.part_id == "bathroom_3") bathroom = r.area_m2(); else smallestBedroom = std::min(smallestBedroom, r.area_m2()); }
    h.check("R1_a_bathroom_nobody_sized_is_smaller_than_every_bedroom_nobody_sized", layout.complete() && bathroom > 0.0 && bathroom < smallestBedroom,
            std::to_string(bathroom) + " m2 against " + std::to_string(smallestBedroom) + " m2");
    std::vector<RequestedSpace> sized = programme; sized[3].min_area_m2 = 12.0;
    const auto withSize = layoutSpaces(sized, Storeys(1), owners, 0.25);
    double sizedBath = 0.0; for (const auto& r : withSize.regions) if (r.part_id == "bathroom_3") sizedBath = r.area_m2();
    h.check("R2_a_size_someone_gave_still_wins_over_the_share_by_use", withSize.complete() && sizedBath + 1e-6 >= 12.0, std::to_string(sizedBath) + " m2");
    h.check("R3_the_shares_by_use_are_the_vocabularys_least_areas",
            nexa::planning::vocabulary::roomShareOf("Living Room") == 9.5 && nexa::planning::vocabulary::roomShareOf("Bedroom 2") == 7.5 && nexa::planning::vocabulary::roomShareOf("Kitchen") == 5.0
                && nexa::planning::vocabulary::roomShareOf("Bathroom 1") == 2.8 && nexa::planning::vocabulary::roomShareOf("Toilet") == 1.1 && nexa::planning::vocabulary::roomShareOf("Utility Room") == 7.5,
            "");
  }

  return h.finish(argc > 1 ? argv[1] : "space-layout-result.json");
}
