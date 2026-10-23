// nexa::planning — where each copy of an opening stands: one rule for the builder and the reader (owner's run of
// 2026-10-19 18:51, plan docs/roadmap/OWNER-RUN-2026-10-19-1851-GAPS-PLAN.md section 3.1).
//
// A counted opening (8 windows, 2 doors) is one part. Its copies go, in order: first the ones nobody placed, by the
// convention - a door on the front of the lowest storey; windows take the sides and storeys in turn, the front first,
// one turn shared by every window part - then the ones a person placed, where they said. Copies a person took away
// keep their turn and are left out, so taking one window away moves no other window.
//
// The storey planner builds from this; the amendment reader asks it which copy is "the window on the Ground Floor at
// the front". Until 2026-10-19 the rule lived only in the planner, so the reader could not know where a copy stood.
#pragma once

#include <algorithm>
#include <string>
#include <vector>

#include "nexa/planning/physical_system_plan.hpp"
#include "nexa/planning/vocabulary.hpp"

namespace nexa::planning {

/** An opening's construction kind, read from its name: construction vocabulary, not a category. */
inline std::string openingKindOfName(const std::string& nameAndId) {
  if (vocabulary::hasWord(nameAndId, {"door", "doors", "gate", "hatch", "entrance"})) return "door";
  if (vocabulary::hasWord(nameAndId, {"window", "windows", "skylight", "glazing"})) return "window";
  return "opening";
}

/**
 * How many of an opening the builder makes when nobody said how many: a window on each side of each storey - the
 * layout the sketch draws when the understanding names no opening at all - and one of anything else. One rule for the
 * sketch, the build and the reader (2026-10-02: the owner's sketch had a window on every side, the finished home one).
 */
inline int conventionalCount(const std::string& kind, std::size_t levels) {
  return kind == "window" ? static_cast<int>(4 * std::max<std::size_t>(1, levels)) : 1;
}

/**
 * The run a person means by a side (N8 step 5). The envelope's front is where its door is, the south run; the back is
 * the north run; left and right are as seen from the front. A compass point is itself. Empty for anything else.
 */
inline std::string sideOfWord(const std::string& word) {
  if (word == "front") return "south";
  if (word == "back" || word == "rear") return "north";
  if (word == "left") return "west";
  if (word == "right") return "east";
  if (word == "north" || word == "south" || word == "east" || word == "west") return word;
  return {};
}
/** The person's word for a run: "front", "back", "left", "right". */
inline std::string wordOfSide(const std::string& run) {
  if (run == "south") return "front";
  if (run == "north") return "back";
  if (run == "west") return "left";
  if (run == "east") return "right";
  return run;
}

/** One opening part, as the layout needs it. `copies`: how many stand (already clamped by the builder). */
struct OpeningCopies {
  std::string part_id, kind;
  int copies = 1;
  std::vector<SemanticPlacement> placed, taken;
};
/** Where one copy stands: its number among the part's copies (0 first), the storey's index from the ground, the run.
 *  `placed`: a person said where this copy goes; the builder never moves it to another side (2026-10-21). */
struct CopyPlace { std::string part_id; int copy = 0; int level = 0; std::string side; bool placed = false; };

/**
 * Every standing copy of every opening part, in order. `levels`: the storeys' part ids by index from the ground. The
 * copy numbers are those of the layout that includes the taken copies, so the builder's piece keys stay as they were.
 */
inline std::vector<CopyPlace> placeOpeningCopies(const std::vector<OpeningCopies>& parts, const std::vector<std::string>& levels) {
  std::vector<CopyPlace> out;
  const int storeys = std::max(1, static_cast<int>(levels.size()));
  static const char* const sides[] = {"south", "east", "north", "west"};
  auto levelIndex = [&](const std::string& id, int fallback) { for (std::size_t i = 0; i < levels.size(); ++i) if (levels[i] == id) return static_cast<int>(i); return fallback; };
  int windowTurn = 0;
  for (const auto& p : parts) {
    int takenTotal = 0; for (const auto& t : p.taken) takenTotal += std::max(0, t.count);
    const int total = std::max(1, p.copies + takenTotal);
    int placedTotal = 0; for (const auto& pl : p.placed) placedTotal += std::max(0, pl.count);
    const int conventional = total - std::min(placedTotal, total);
    std::vector<int> takenLeft; for (const auto& t : p.taken) takenLeft.push_back(std::max(0, t.count));
    for (int c = 0; c < total; ++c) {
      int level = 0; std::string side = "south"; bool placedHere = false;
      if (c >= conventional) {
        // which placement this copy belongs to; what it does not say (the storey, the side) is the convention's
        int nth = c - conventional; const SemanticPlacement* pl = nullptr;
        for (const auto& group : p.placed) { if (nth < std::max(0, group.count)) { pl = &group; break; } nth -= std::max(0, group.count); }
        if (p.kind != "door") { level = (windowTurn / 4) % storeys; side = sides[windowTurn % 4]; }
        if (pl) {
          level = levelIndex(pl->level, level);
          if (const std::string s = sideOfWord(pl->side); !s.empty()) side = s;
          placedHere = true;
        }
      } else if (p.kind != "door") { level = (windowTurn / 4) % storeys; side = sides[windowTurn % 4]; ++windowTurn; }
      // a copy the person took away keeps its turn and is left out
      bool gone = false;
      for (std::size_t t = 0; t < p.taken.size() && !gone; ++t) {
        if (takenLeft[t] <= 0) continue;
        const auto& tk = p.taken[t];
        const bool levelOk = tk.level.empty() || levelIndex(tk.level, -1) == level;
        const std::string ts = sideOfWord(tk.side);
        const bool sideOk = ts.empty() || ts == side;
        if (levelOk && sideOk) { --takenLeft[t]; gone = true; }
      }
      if (!gone) out.push_back({p.part_id, c, level, side, placedHere});
    }
  }
  return out;
}

}  // namespace nexa::planning
