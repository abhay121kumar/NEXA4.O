// nexa::application — derived claims: what the roles make certain, written into the graph with provenance 'derived'.
//
// A small model says "attached_to" for almost everything and rarely says "above". Once every part has a role (pass
// B3), two things follow without any knowledge of what the thing is:
//
//   1. an opening that is attached_to a structural element passes through it: attached_to -> opens_through
//   2. storeys whose names carry ordinals (basement, ground, first, second, ..., top) stand in that order: when no
//      above/below relation orders two levels, an 'above' relation is added between each adjacent pair
//
// Both are construction vocabulary, not a category; both carry provenance Derived and name their rule as the source,
// so a person can see which relations the model gave and which NEXA inferred from the model's own roles and names.
#pragma once

#include <algorithm>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "nexa/application/request_anchor.hpp"
#include "nexa/foundation/logger.hpp"
#include "nexa/knowledge/graph.hpp"
#include "nexa/knowledge/relations.hpp"
#include "nexa/knowledge/validator.hpp"
#include "nexa/planning/vocabulary.hpp"

namespace nexa::application {

/** How every source written by a person's amendment begins; the Studio's cards read it to say "said by you". */
inline constexpr const char* kSaidByThePerson = "the person, amending the understanding: ";

namespace derive_detail {
// The construction vocabulary itself (ordinal storey names) lives in planning/vocabulary.hpp, shared with the building
// capability's own layout step; these are the graph-typed conveniences the derivations use.
inline std::optional<double> storeyOrdinal(const std::string& name) { return nexa::planning::vocabulary::storeyOrdinal(name); }
inline bool isStoreyByName(const nexa::knowledge::PhysicalPart& p) { return nexa::planning::vocabulary::isStoreyName(p.name); }
/** "Doors" reads as many, "door" as one: for the notes' grammar only ("the Doors are", "the door is"). */
inline bool soundsPlural(const std::string& name) {
  const std::string w = nexa::planning::vocabulary::headWord(name);
  return w.size() > 2 && w.back() == 's' && w.compare(w.size() - 2, 2, "ss") != 0;
}
}  // namespace derive_detail

/** One circle of 'supports' statements - each part carrying the next and the last carrying the first - as indices into
 *  g.relationships in the order the circle runs; empty when there is none. */
inline std::vector<std::size_t> supportCircle(const nexa::knowledge::PhysicalGraph& g) {
  using nexa::knowledge::RelationType;
  std::map<std::string, std::vector<std::size_t>> carries;
  for (std::size_t i = 0; i < g.relationships.size(); ++i) if (g.relationships[i].type == RelationType::Supports) carries[g.relationships[i].from].push_back(i);
  std::map<std::string, int> state; std::vector<std::size_t> path, circle;
  std::function<bool(const std::string&)> walk = [&](const std::string& u) -> bool {
    state[u] = 1;
    for (const std::size_t e : carries[u]) {
      const std::string& v = g.relationships[e].to;
      path.push_back(e);
      if (state[v] == 1) { for (auto it = path.rbegin(); it != path.rend(); ++it) { circle.push_back(*it); if (g.relationships[*it].from == v) break; } return true; }
      if (state[v] == 0 && walk(v)) return true;
      path.pop_back();
    }
    state[u] = 2;
    return false;
  };
  for (const auto& p : g.parts) if (state[p.id] == 0 && walk(p.id)) break;
  std::reverse(circle.begin(), circle.end());
  return circle;
}

/** Applies the derivations; returns how many roles or relations were changed or added. Safe to call more than once. */
inline int deriveFromRoles(nexa::knowledge::PhysicalGraph& g) {
  using namespace nexa::knowledge;
  int changed = 0;
  // 0. a part named as a storey is a storey (the 7B called "ground floor" and "first floor" structural elements, and
  //    without a level no envelope can be raised); what the model called it is said in plain words for the record.
  //    (Until 2026-10-02 the note read "'X' is treated as a storey by its name; the model called it <role id>"; rule 0b
  //    still reads that form in answers saved before then. A note in the new form is only ever written for a true
  //    storey name, which 0b never has to undo.)
  for (auto& p : g.parts) {
    if (p.role == PartRole::Level || !derive_detail::isStoreyByName(p)) continue;
    // what the PERSON said a part is ("the first floor is a room") outranks what its name suggests (evidence wins)
    if (p.provenance == Provenance::UserStated && p.source.rfind(kSaidByThePerson, 0) == 0) continue;
    if (p.role != PartRole::Unknown) {
      const bool many = derive_detail::soundsPlural(p.name);
      g.uncertainties.push_back("The model called the " + p.name + " " + nexa::planning::vocabulary::plainRoleWords(name(p.role), many) + ". "
                                + (many ? "They are floors by their name, so NEXA treats them as floors." : "It is a floor by its name, so NEXA treats it as one."));
    }
    p.role = PartRole::Level; ++changed;
  }
  // 0b. repair of NEXA's own earlier misreading (2026-10-02). Before the head-word rule, rule 0 made "Ground Floor
  //     Rooms" a storey because "Ground Floor" is in its name, and recorded it as "'X' is treated as a storey by its
  //     name; the model called it R". Understandings saved since then still carry the wrong role. When the name is not
  //     a storey name by the head-word rule, the model's own role comes back, the "from the request" mark the old
  //     matching gave it is removed (the person named the floor, not the rooms), and the correction is said plainly.
  {
    const std::string marker = "' is treated as a storey by its name; the model called it ";
    for (auto& p : g.parts) {
      if (p.role != PartRole::Level || derive_detail::isStoreyByName(p)) continue;
      const std::string note = "'" + p.name + marker;
      for (auto it = g.uncertainties.begin(); it != g.uncertainties.end(); ++it) {
        if (it->rfind(note, 0) != 0) continue;
        const auto restored = roleFrom(it->substr(note.size()));
        if (!restored || *restored == PartRole::Level) break;
        p.role = *restored;
        if (p.provenance == Provenance::UserStated && p.source == "the request") { p.provenance = Provenance::ModelInferred; p.source.clear(); }
        g.uncertainties.erase(it);
        g.uncertainties.push_back("The model called '" + p.name + "' a " + std::string(name(*restored)) + ". NEXA had wrongly read it as a floor, and has put it back.");
        NEXA_LOG_WARNING("Role restored : '" + p.name + "' is " + std::string(name(*restored)) + " again; it is not a floor by its head word");
        ++changed;
        break;
      }
    }
  }
  // 0d. a floor nobody asked for (2026-10-02, live acceptance round 2 run 1: the model gave its "Floors" - the floor
  //     structure - the role level beside the Ground Floor and First Floor the request named, so a two-storey request
  //     had three floors and the staircase three to choose from). When the request asks for N floors and N floors carry
  //     storey names, a floor-role part whose name is only floor-structure words with no number ("Floors", "Floor
  //     Slabs"; planning/vocabulary namesTheFloorStructure) is the floor structure, not a storey. Any other extra floor
  //     ("Mezzanine Floor") is left for the person, who is asked which is not one.
  {
    const auto anchor = anchorFor(g);
    if (anchor.levelRequirementIsResolved()) {
      int levels = 0, named = 0;
      for (const auto& p : g.parts) if (p.role == PartRole::Level) { ++levels; if (derive_detail::isStoreyByName(p)) ++named; }
      if (levels > *anchor.level_count && named == *anchor.level_count)
        for (auto& p : g.parts) {
          if (p.role != PartRole::Level || derive_detail::isStoreyByName(p)) continue;
          if (p.provenance == Provenance::UserStated && p.source.rfind(kSaidByThePerson, 0) == 0) continue;
          if (!nexa::planning::vocabulary::namesTheFloorStructure(p.name)) continue;
          p.role = PartRole::StructuralElement; ++changed;
          g.uncertainties.push_back("The model called the " + p.name + " a floor, but you asked for " + std::to_string(*anchor.level_count)
                                    + " floors and the answer already has them. '" + p.name + "' with no number is the floor structure, so NEXA treats it as a solid part.");
          NEXA_LOG_WARNING("Extra floor : '" + p.name + "' is not a storey (no ordinal, and the request's " + std::to_string(*anchor.level_count) + " floors are named); treated as the floor structure");
        }
    }
  }
  // 0e. the one floor part that stands for the floors asked for (the owner's run of 2026-10-20 07:17, "create two floors
  //     house": the model answered ONE part "Floors" with the role level, so NEXA built one storey, and when asked why
  //     said "there is 1 floors"). When the request fixes how many floors there are (N > 1), and the answer's only
  //     floor is one part whose name means the floors themselves ("Floors", "Storeys", "Levels": vocabulary
  //     meansTheLevels) with no number of its own and no ordinal, that part is the N floors in one word, not one of
  //     them. It becomes the lowest storey by its plain name (its id kept, so everything the answer put on the floors
  //     stays on it) and the other N-1 storeys are made beside it, each named by its place from the ground - the same
  //     names completion gives a storey nobody named. The inverse case (the request's floors named AND a "Floors"
  //     part) is rule 0d above. Said in plain words for the record; nothing the person stated is overridden.
  {
    const auto anchor = anchorFor(g);
    if (anchor.levelRequirementIsResolved() && *anchor.level_count > 1) {
      std::vector<std::size_t> levels; for (std::size_t i = 0; i < g.parts.size(); ++i) if (g.parts[i].role == PartRole::Level) levels.push_back(i);
      if (levels.size() == 1) {
        PhysicalPart& one = g.parts[levels.front()];
        const bool theFloors = nexa::planning::vocabulary::meansTheLevels(one.name) && !derive_detail::isStoreyByName(one) && !one.count_stated && one.count <= 1
                             && !(one.provenance == Provenance::UserStated && one.source.rfind(kSaidByThePerson, 0) == 0);
        if (theFloors) {
          const int n = *anchor.level_count;
          const std::string was = one.name;
          const std::string system = one.system, oneId = one.id;
          // what the answer said carries "the floors" carries each of them: copied to every floor made here, so the
          // load path the answer gave reaches the top storey (the gate asks for it) and nothing is asked twice
          std::vector<PhysicalRelation> carriers;
          for (const auto& r : g.relationships) if (r.type == RelationType::Supports && r.to == oneId) carriers.push_back(r);
          std::vector<std::string> made;
          one.name = nexa::planning::vocabulary::storeyNameFor(0);
          one.provenance = Provenance::Derived;
          one.source = "derived: '" + was + "' stands for the " + std::to_string(n) + " floors the request asks for; this is the lowest";
          made.push_back(one.name);
          for (int k = 1; k < n; ++k) {
            const std::string plain = nexa::planning::vocabulary::storeyNameFor(k);
            bool taken = false; for (const auto& q : g.parts) if (nexa::planning::vocabulary::wordsOf(q.name) == nexa::planning::vocabulary::wordsOf(plain)) taken = true;
            if (taken) continue;
            PhysicalPart np; np.name = plain; np.role = PartRole::Level; np.system = system; np.count = 1;
            np.provenance = Provenance::Derived; np.source = "derived: '" + was + "' stands for the " + std::to_string(n) + " floors the request asks for; this is floor " + std::to_string(k + 1);
            std::string base; for (unsigned char c : plain) base += std::isalnum(c) ? static_cast<char>(std::tolower(c)) : '_';
            std::string id = base; for (int suffix = 2; g.part(id) != nullptr; ++suffix) id = base + "_" + std::to_string(suffix);
            np.id = id;
            g.parts.push_back(np);   // `one` may dangle after this push: nothing below reads it
            for (const auto& c : carriers) { PhysicalRelation r = c; r.to = id; r.provenance = Provenance::Derived; r.source = "derived: what carries the floors carries each floor"; g.relationships.push_back(r); }
            made.push_back(plain);
          }
          ++changed;
          std::string list; for (std::size_t i = 0; i < made.size(); ++i) list += (i == 0 ? "" : i + 1 == made.size() ? " and " : ", ") + made[i];
          g.uncertainties.push_back("The answer gave one part '" + was + "' for the " + std::to_string(n) + " floors you asked for. NEXA made them " + list
                                    + "; what the answer put on the floors is on the " + made.front() + ".");
          NEXA_LOG_INFO("Floors by the request : '" + was + "' stood for " + std::to_string(n) + " floors; now " + list);
        }
      }
    }
  }
  // 0c. a part named as an opening is an opening (2026-10-02: a live answer of the frozen home called its "Windows" and
  //     "Doors" equipment, so the home had no door or window that counted, and nothing for a wall to host). What a word
  //     names is NEXA's knowledge (planning/vocabulary roleOfWord); the head word decides, so "Door Handles" stay what
  //     they are. What the person said a part is is never overridden. Only for a thing with floors: a door is an opening
  //     in a WALL in construction vocabulary, while a car's doors are panels and must stay what the model said.
  const bool storeyed = std::any_of(g.parts.begin(), g.parts.end(), [](const PhysicalPart& q) { return q.role == PartRole::Level; });
  for (auto& p : g.parts) {
    if (!storeyed) break;
    if (p.role == PartRole::Opening || p.role == PartRole::Level) continue;
    if (p.provenance == Provenance::UserStated && p.source.rfind(kSaidByThePerson, 0) == 0) continue;
    if (nexa::planning::vocabulary::roleOfWord(nexa::planning::vocabulary::headWord(p.name)) != "opening") continue;
    const std::string was = nexa::planning::vocabulary::plainRoleWords(name(p.role), false);
    p.role = PartRole::Opening; ++changed;
    const bool many = derive_detail::soundsPlural(p.name);
    g.uncertainties.push_back("The model called the " + p.name + " " + was + ". NEXA treats " + (many ? "them as openings" : "it as an opening") + " in a wall, which is what the name says.");
    NEXA_LOG_INFO("Role by name : '" + p.name + "' is an opening (the model said " + was + ")");
  }
  // 1. (N7R.1) an opening ATTACHED TO a structural element is no longer rewritten as opening THROUGH it. Attachment says
  //    two parts touch; hosting says one is an aperture in the other, and the model did not say that. The edge stays
  //    exactly as stated, and the hosting is recorded as an open question, which the bounded relation-completion
  //    request asks of the model with the touching parts as the only allowed answers. Nothing here guesses.
  //    (The open questions themselves are computed by openRelationQuestions() and asked by the bounded relation
  //    completion round in the application, which records what was asked, answered and left open.)
  // 1b. an opening the answer put IN a solid part opens through it (the owner's run of 2026-10-20 07:17: the model's
  //     parents answer said the Windows and the Doors are mounted in the Walls, yet NEXA asked the person "Is it in
  //     the Walls?" - a question whose answer it already had). A parent is not attachment: the parents pass asks
  //     "the part it is mounted in or on", and an opening mounted in a solid part is an aperture in it, which is what
  //     hosting means. Only a solid parent counts: a storey the model put an opening "in" says where it is, not what
  //     it is in (2026-10-15), and so does the floor structure. N7R.1 stands: attachment alone is still asked, never
  //     rewritten.
  //     The same when what the answer says the opening passes through are rooms or floors only (2026-10-31, the live run of
  //     the owner's exact example at 1920x1080: the Window and the Door were put in the Wall and also said to open through
  //     the Kitchen, the Hall and the bedrooms - rooms, which an opening opens onto, not through - and the house was refused
  //     for an unhosted door). Those statements stay as the model gave them; an opening already through a solid part is
  //     left as it is.
  auto solid = [](const PhysicalPart* p) {
    return p && (p->role == PartRole::StructuralElement || p->role == PartRole::Unknown) && !nexa::planning::vocabulary::namesTheFloorStructure(p->name);
  };
  for (const auto& o : g.parts) {
    if (o.role != PartRole::Opening || o.parent.empty()) continue;
    const auto through = hostsOf(g, o.id);
    if (std::any_of(through.begin(), through.end(), [&](const std::string& h) { return solid(g.part(h)); })) continue;
    const PhysicalPart* host = g.part(o.parent);
    if (!solid(host)) continue;
    PhysicalRelation r; r.from = o.id; r.to = host->id; r.type = RelationType::OpensThrough;
    r.provenance = Provenance::Derived; r.source = "derived: the answer put it in the " + host->name;
    g.relationships.push_back(r); ++changed;
    NEXA_LOG_INFO("Opening placed : '" + o.name + "' opens through '" + host->name + "' (the answer put it in that part)");
  }
  // 2. storeys ordered by the ordinals in their names, where the model gave no order
  std::vector<std::pair<double, std::string>> ordered;
  for (const auto& p : g.parts) if (p.role == PartRole::Level) if (auto o = derive_detail::storeyOrdinal(p.name)) ordered.push_back({*o, p.id});
  std::stable_sort(ordered.begin(), ordered.end(), [](const auto& x, const auto& y) { return x.first < y.first; });
  auto orderedAlready = [&](const std::string& a, const std::string& b) {
    for (const auto& r : g.relationships)
      if ((r.type == RelationType::Above || r.type == RelationType::Below) && ((r.from == a && r.to == b) || (r.from == b && r.to == a))) return true;
    return false;
  };
  // A MODEL statement that puts the storeys in the opposite order of their own names is removed (2026-10-02, root cause
  // of homes built upside down: the 7B wrote {"from":"ground_floor","to":"first_floor","type":"above"} in 3 of 5 runs,
  // and the rule above treated ANY order statement as settling the pair). What the names mean is knowledge and outranks
  // the model's guess (evidence wins); a statement the PERSON made is never overridden. The removal is said in plain words.
  auto nameOf = [&](const std::string& id) { const auto* p = g.part(id); return p ? p->name : id; };
  for (std::size_t i = 1; i < ordered.size(); ++i) {
    if (ordered[i].first == ordered[i - 1].first) continue;
    const std::string& lower = ordered[i - 1].second; const std::string& upper = ordered[i].second;
    for (auto it = g.relationships.begin(); it != g.relationships.end();) {
      const bool inverted = (it->type == RelationType::Above && it->from == lower && it->to == upper)
                         || (it->type == RelationType::Below && it->from == upper && it->to == lower);
      if (inverted && it->provenance != Provenance::UserStated) {
        g.uncertainties.push_back("The model put '" + nameOf(lower) + "' above '" + nameOf(upper) + "'. A '" + nameOf(lower) + "' is below a '"
                                  + nameOf(upper) + "', so NEXA corrected the order.");
        NEXA_LOG_WARNING("Floor order corrected : the model put '" + nameOf(lower) + "' above '" + nameOf(upper) + "'; by what the names mean it is the lower one, so the model's statement is removed");
        it = g.relationships.erase(it); ++changed; continue;
      }
      ++it;
    }
  }
  for (std::size_t i = 1; i < ordered.size(); ++i) {
    const std::string& lower = ordered[i - 1].second; const std::string& upper = ordered[i].second;
    if (ordered[i].first == ordered[i - 1].first || orderedAlready(lower, upper)) continue;
    PhysicalRelation r; r.from = upper; r.to = lower; r.type = RelationType::Above; r.axis = Axis::Z;
    r.provenance = Provenance::Derived; r.source = "derived: storeys named with ordinals stand in that order";
    g.relationships.push_back(r); ++changed;
  }
  // 3. a staircase joins the floors it stands between (owner ruling 2026-10-02: NEXA's knowledge, not the person's job).
  //    With exactly two floors there is no doubt which two: every circulation part not yet said to connect a floor
  //    connects both. With three or more floors which ones it joins is a real question, so nothing is derived here.
  {
    std::vector<std::string> levels;
    for (const auto& p : g.parts) if (p.role == PartRole::Level) levels.push_back(p.id);
    if (levels.size() == 2) {
      for (const auto& c : g.parts) {
        if (c.role != PartRole::Circulation) continue;
        bool connectsAny = false;
        for (const auto& r : g.relationships)
          if (r.type == RelationType::Connects && ((r.from == c.id && (r.to == levels[0] || r.to == levels[1])) || (r.to == c.id && (r.from == levels[0] || r.from == levels[1])))) connectsAny = true;
        if (connectsAny) continue;
        for (const auto& l : levels) {
          PhysicalRelation r; r.from = c.id; r.to = l; r.type = RelationType::Connects;
          r.provenance = Provenance::Derived; r.source = "derived: a staircase joins the floors it stands between, and there are exactly two";
          g.relationships.push_back(r); ++changed;
        }
        NEXA_LOG_INFO("Staircase joined : '" + c.name + "' connects '" + nameOf(levels[0]) + "' and '" + nameOf(levels[1]) + "' (worked out by NEXA: the only two floors)");
      }
    }
  }
  // 4. a support circle cannot stand (2026-10-02, a live answer: the Roof holds up the Structural Frame, which holds up
  //    the Walls, which hold up the Roof - each part carrying itself; the planner refused it as SUPPORT_CYCLE and nothing
  //    the person could say was offered). A part rests on what is below it: a roof covers the top, a foundation is at the
  //    bottom, floors stand in the order their names give. In a circle, the model's statement whose supporter stands
  //    highest is the wrong one; it is removed and said plainly. A circle NEXA cannot rank that way is left for the
  //    person, and nothing the person stated is ever removed.
  {
    namespace voc = nexa::planning::vocabulary;
    auto heightOf = [&](const PhysicalPart& p) -> std::optional<double> {
      if (voc::namesTheTopCovering(p.name)) return 1e6;
      if (voc::namesTheGround(p.name)) return -1e6;
      if (p.role == PartRole::Level) if (auto o = derive_detail::storeyOrdinal(p.name)) return *o;
      return std::nullopt;
    };
    for (int guard = 0; guard < 16; ++guard) {
      const std::vector<std::size_t> circle = supportCircle(g);   // in the order it runs
      if (circle.empty()) break;
      std::optional<std::size_t> wrong; double highest = -1e18;
      for (const std::size_t e : circle) {
        const auto& r = g.relationships[e];
        if (r.provenance == Provenance::UserStated) continue;
        const PhysicalPart* s = g.part(r.from); const PhysicalPart* t = g.part(r.to);
        const auto hs = s ? heightOf(*s) : std::nullopt;
        if (!hs) continue;
        const auto ht = t ? heightOf(*t) : std::nullopt;
        if (ht && *ht >= *hs) continue;   // the supporter is not above what it holds: this statement may be right
        if (*hs > highest) { highest = *hs; wrong = e; }
      }
      if (!wrong) break;   // nothing NEXA can rank: the person is asked
      std::string around;   // the circle in the order it runs: "the Roof holds up the Frame, which holds up the Walls, ..."
      for (const std::size_t e : circle)
        around += (around.empty() ? "the " + nameOf(g.relationships[e].from) + " holds up the " : std::string(", which holds up the ")) + nameOf(g.relationships[e].to);
      const PhysicalRelation removed = g.relationships[*wrong];
      g.relationships.erase(g.relationships.begin() + static_cast<std::ptrdiff_t>(*wrong));
      g.uncertainties.push_back("The model said " + around + ": a circle in which each part would carry itself. The " + nameOf(removed.from)
                                + " stands highest and rests on what is below it, so NEXA removed 'the " + nameOf(removed.from) + " holds up the " + nameOf(removed.to) + "'.");
      NEXA_LOG_WARNING("Support circle broken : removed the model's '" + removed.from + " supports " + removed.to + "' - the supporter stands highest in the circle");
      ++changed;
    }
  }
  // 5. an opening the answer placed nowhere, in a thing with exactly one wall part, is in that wall (owner, 2026-10-02:
  //    "put a door in the wall" is obvious). Only an opening with no hosting at all: one the model said is attached to
  //    something keeps the N7R.1 rule above (its hosting is asked, never rewritten).
  {
    std::vector<std::string> walls;   // only a solid part can be a wall: never a floor, a room or another opening
    auto keep = [&](const std::string& id) { const PhysicalPart* w = g.part(id); if (w && (w->role == PartRole::StructuralElement || w->role == PartRole::Unknown) && std::find(walls.begin(), walls.end(), id) == walls.end()) walls.push_back(id); };
    for (const auto& r : g.relationships) if (r.type == RelationType::OpensThrough) keep(r.to);
    if (walls.empty())
      for (const auto& p : g.parts) if ((p.role == PartRole::StructuralElement || p.role == PartRole::Unknown) && nexa::planning::vocabulary::namesWalls(p.name)) keep(p.id);
    // a thing with floors only, as for rule 0c: an opening in a wall is construction vocabulary
    const bool hasFloors = std::any_of(g.parts.begin(), g.parts.end(), [](const PhysicalPart& q) { return q.role == PartRole::Level; });
    //   The same for an opening the answer put in no solid part (2026-10-31, the live run of the owner's exact example at
    //   04:59: the Door was put in the "Structure" - a name that also means the floor structure, so rule 1b does not take
    //   it - and said to open through the "Interior", a room; NEXA asked "Is it in the Wall?", the one answer it offered).
    //   What the answer said of it stays; what it was said to be in or to pass through is named in the note.
    //   Among several wall parts (2026-10-31, the live run at 14:59: a Door put in the "Structure" beside an Exterior Wall
    //   and an Interior Wall, and NEXA asked "Is it in the Exterior Wall?" - the one answer it offered): the outer wall by
    //   its name, or else the wall the answer already put the thing's other openings through, is the one; with neither,
    //   the question stays.
    std::string host, hostWhy;
    if (walls.size() == 1) { host = walls.front(); hostWhy = "There is one wall part, the " + nameOf(host) + ", so NEXA put "; }
    else if (walls.size() > 1) {
      std::vector<std::string> outer;
      for (const auto& w : walls) if (const PhysicalPart* wp = g.part(w)) if (nexa::planning::vocabulary::hasWord(wp->name + " " + wp->id, {"exterior", "external", "outer", "outside", "perimeter"})) outer.push_back(w);
      if (outer.size() == 1) { host = outer.front(); hostWhy = "There are " + std::to_string(walls.size()) + " wall parts, and the " + nameOf(host) + " is the outer one, so NEXA put "; }
      else {
        std::map<std::string, int> holds;
        for (const auto& r : g.relationships) if (r.type == RelationType::OpensThrough && std::find(walls.begin(), walls.end(), r.to) != walls.end()) ++holds[r.to];
        std::string most; int n = 0; bool tie = false;
        for (const auto& [w, k] : holds) { if (k > n) { most = w; n = k; tie = false; } else if (k == n) tie = true; }
        if (!most.empty() && !tie) { host = most; hostWhy = "There are " + std::to_string(walls.size()) + " wall parts, and the answer put the other openings in the " + nameOf(host) + ", so NEXA put "; }
      }
    }
    if (!host.empty() && hasFloors)
      for (auto& o : g.parts) {
        if (o.role != PartRole::Opening) continue;
        bool hosted = false, ontoRoom = false;
        std::string through;   // the rooms or floors the answer said it opens through
        for (const auto& r : g.relationships) {
          if (r.from != o.id) continue;
          const PhysicalPart* to = g.part(r.to);
          if (r.type == RelationType::AttachedTo) hosted = true;
          else if (r.type == RelationType::OpensThrough) {
            if (to && (to->role == PartRole::StructuralElement || to->role == PartRole::Unknown)) hosted = true;
            else through += (through.empty() ? "the " : " and the ") + nameOf(r.to);
            if (to && to->role == PartRole::Space) ontoRoom = true;
          }
        }
        if (hosted) continue;
        const PhysicalPart* in = o.parent.empty() ? nullptr : g.part(o.parent);
        // placed nowhere at all, or said to open through a room (which it opens onto); an opening put in or on a floor says
        // where it is, and stays a question (the owner's run of 2026-10-15; open_questions Q9, construction_gate G3)
        //   an opening put in the "Structure" - the frame, which rule 1b does not take as its host - and nowhere else is
        //   placed nowhere too (2026-10-31, the live run at 14:59: the Door's only place was the Structure, said to open
        //   through nothing, beside an Exterior Wall and an Interior Wall)
        const bool inTheFrame = in && (in->role == PartRole::StructuralElement || in->role == PartRole::Unknown) && nexa::planning::vocabulary::namesTheFloorStructure(in->name);
        if (!(( !in && through.empty()) || ontoRoom || (inTheFrame && through.empty()))) continue;
        if (in && (in->role == PartRole::StructuralElement || in->role == PartRole::Unknown) && !nexa::planning::vocabulary::namesTheFloorStructure(in->name)) continue;   // rule 1b's
        const bool many = derive_detail::soundsPlural(o.name);
        const std::string them = many ? "them" : "it";
        std::string said;   // " (the answer put it in the Structure and said it opens through the Interior)"
        if (in) said = "put " + them + " in the " + in->name;
        if (!through.empty()) said += (said.empty() ? "" : " and ") + std::string("said ") + them + (many ? " open" : " opens") + " through " + through;
        if (!said.empty()) said = " (the answer " + said + ")";
        PhysicalRelation r; r.from = o.id; r.to = host; r.type = RelationType::OpensThrough;
        r.provenance = Provenance::Derived; r.source = walls.size() == 1 ? "derived: an opening is in a wall, and there is one" : "derived: an opening is in the outer wall when nothing says which";
        g.relationships.push_back(r); ++changed;
        g.uncertainties.push_back("The answer did not say which wall the " + o.name + (many ? " are" : " is") + " in" + said + ". " + hostWhy + them + " there.");
        NEXA_LOG_INFO("Opening placed : '" + o.name + "' opens through '" + nameOf(host) + "' (worked out by NEXA: " + (walls.size() == 1 ? "the only wall part" : "the outer wall") + ")");
      }
  }
  return changed;
}

}  // namespace nexa::application
