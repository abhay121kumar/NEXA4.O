// nexa::planning — word helpers and construction vocabulary shared by planners and providers.
//
// The knowledge module has its own word helpers for validating what a model said; the planning module cannot include
// knowledge (planning is domain-neutral and sits below it), and a construction provider cannot include the
// application. So the few word operations that planning and providers need live here: lower-casing, splitting into
// words, plural-tolerant word equality, slugs, and the ordinals a storey name carries (basement, ground, first, 2nd,
// level 3). None of this names a category: "ground floor" is construction vocabulary, not "home".
#pragma once

#include <algorithm>
#include <cctype>
#include <initializer_list>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace nexa::planning::vocabulary {

inline std::string lower(std::string s) { for (auto& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); return s; }

/** Lower-case alphanumeric words; underscores and hyphens split words ("ground_floor" -> ground, floor). */
inline std::vector<std::string> wordsOf(const std::string& s) {
  std::vector<std::string> out; std::string cur;
  for (unsigned char c : s) {
    if (std::isalnum(c)) cur += static_cast<char>(std::tolower(c));
    else if (!cur.empty()) { out.push_back(cur); cur.clear(); }
  }
  if (!cur.empty()) out.push_back(cur);
  return out;
}

/** Plural-tolerant equality of two lower-case words: wall/walls, box/boxes, storey/storeys. */
inline bool sameWord(const std::string& a, const std::string& b) {
  return a == b || a + "s" == b || a == b + "s" || a + "es" == b || a == b + "es";
}

/** Whether any word of `text` answers to any of the given words. */
inline bool hasWord(const std::string& text, std::initializer_list<const char*> words) {
  const auto have = wordsOf(text);
  for (const char* w : words) for (const auto& h : have) if (sameWord(w, h)) return true;
  return false;
}

/** Whether `text` holds every word of `phrase`, plurals either way ("Master Bedroom" holds "bedroom"; "Store Room" does
 *  not hold "living room"): how a name answers to a kind of space a person asked for (2026-10-30). */
inline bool holdsAll(const std::string& text, const std::string& phrase) {
  auto have = wordsOf(text);
  const auto want = wordsOf(phrase);
  if (want.empty()) return false;
  // a name with its number run on holds the word before the number (2026-10-31, the live answer of 04:59 named its rooms
  // "Bedroom1", "Bedroom2", "Bedroom3": none answered to "bedroom", and a fourth bedroom was added for the three asked)
  for (std::size_t i = 0, n = have.size(); i < n; ++i) {
    std::size_t k = have[i].size();
    while (k > 0 && std::isdigit(static_cast<unsigned char>(have[i][k - 1]))) --k;
    if (k > 0 && k < have[i].size()) have.push_back(have[i].substr(0, k));
  }
  for (const auto& w : want) if (std::none_of(have.begin(), have.end(), [&](const std::string& h) { return sameWord(w, h); })) return false;
  return true;
}
/** Whether `text` holds every word of any one of `phrases`. */
inline bool holdsAny(const std::string& text, const std::vector<std::string>& phrases) {
  return std::any_of(phrases.begin(), phrases.end(), [&](const std::string& p) { return holdsAll(text, p); });
}

/** "Connecting Rod" -> connecting_rod: the same slug the knowledge module makes, so ids agree across modules. */
inline std::string slugify(const std::string& name) {
  std::string s; bool gap = false;
  for (unsigned char c : name) {
    if (std::isalnum(c)) { if (gap && !s.empty()) s += '_'; s += static_cast<char>(std::tolower(c)); gap = false; }
    else gap = true;
  }
  if (s.size() > 60) s.resize(60);
  while (!s.empty() && s.back() == '_') s.pop_back();
  if (!s.empty() && std::isdigit(static_cast<unsigned char>(s.front()))) s = "p_" + s;
  if (s.size() == 1) s += "_1";
  return s;
}

/** The storey an ordinal name denotes; nullopt when the name carries none. Lower numbers are lower storeys. */
inline std::optional<double> storeyOrdinal(const std::string& name) {
  static const std::pair<const char*, double> table[] = {
      {"cellar", -1}, {"basement", -1}, {"lower", -0.5}, {"ground", 0}, {"first", 1}, {"second", 2}, {"third", 3}, {"fourth", 4},
      {"fifth", 5}, {"sixth", 6}, {"seventh", 7}, {"eighth", 8}, {"ninth", 9}, {"tenth", 10}, {"upper", 50}, {"top", 100},
      {"attic", 100}, {"loft", 100}, {"penthouse", 100}};
  for (const auto& w : wordsOf(name)) {
    for (const auto& [k, v] : table) if (w == k) return v;
    // "1st", "2nd", "3rd", "4th", "level 2"
    std::string digits; for (char c : w) { if (std::isdigit(static_cast<unsigned char>(c))) digits += c; else break; }
    if (!digits.empty() && digits.size() <= 2 && (digits.size() == w.size() || w.substr(digits.size()) == "st" || w.substr(digits.size()) == "nd" || w.substr(digits.size()) == "rd" || w.substr(digits.size()) == "th"))
      return std::stod(digits);
  }
  return std::nullopt;
}

/** The plain name of the storey at `ordinal` from the ground (0 = Ground Floor, 1 = First Floor, ...): what a person
 *  calls the floor NEXA adds from a stated count, instead of "level 2" (2026-10-18). "Floor N" past the tenth. */
inline std::string storeyNameFor(int ordinal) {
  static const char* names[] = {"Ground Floor", "First Floor", "Second Floor", "Third Floor", "Fourth Floor", "Fifth Floor", "Sixth Floor", "Seventh Floor", "Eighth Floor", "Ninth Floor", "Tenth Floor"};
  if (ordinal >= 0 && ordinal < 11) return names[ordinal];
  return "Floor " + std::to_string(ordinal + 1);
}

/**
 * What kind of part an ordinary word names, as a role name the knowledge layer reads ("opening", "circulation",
 * "space", "level", "structural_element"), or "" when the word says nothing about it. Used when a PERSON adds or
 * describes a part in a sentence ("add a door in the walls", "the ground floor rooms are rooms"), so NEXA knows a door
 * is an opening without being told (owner ruling 2026-10-02: NEXA has knowledge about what the terms mean).
 */
/** Every ordinary word for a kind of part, with the role it names: the one table roleOfWord reads, and the words a
 *  near miss is measured against ("chiminey" is a letter from "chimney"; 2026-10-18). */
inline const std::vector<std::pair<std::string, std::string>>& partWords() {
  static const std::vector<std::pair<std::string, std::string>> table = [] {
    std::vector<std::pair<std::string, std::string>> t;
    auto add = [&](const char* role, std::initializer_list<const char*> words) { for (const char* w : words) t.emplace_back(w, role); };
    add("opening", {"door", "doors", "window", "windows", "opening", "openings", "hatch", "hatches", "skylight", "skylights", "vent", "vents", "doorway", "doorways"});
    add("circulation", {"stair", "stairs", "staircase", "staircases", "stairway", "stairways", "ramp", "ramps", "ladder", "ladders", "lift", "lifts", "elevator", "elevators"});
    add("level", {"floor", "floors", "storey", "storeys", "story", "stories", "level", "levels"});
    add("space", {"room", "rooms", "space", "spaces", "kitchen", "kitchens", "hall", "halls", "hallway", "hallways"});
    // the rooms roomPurposeOf (below) already reads by what people do in them (2026-11-04, the owner's run of 2026-10-31:
    // a word this table did not hold was added as a solid block on the roof - "add a toilet" would have been one); only the
    // nouns that name a room alone, never "bed" or "bath", which name furniture as often
    add("space", {"toilet", "toilets", "washroom", "washrooms", "lavatory", "lavatories", "store", "stores", "storeroom", "storerooms",
                  "pantry", "pantries", "kitchenette", "kitchenettes", "study", "studies", "office", "offices", "garage", "garages",
                  "lounge", "lounges", "porch", "porches", "verandah", "verandahs", "veranda", "verandas", "lobby", "lobbies",
                  "corridor", "corridors", "passage", "passages", "nursery", "nurseries"});
    add("structural_element", {"wall", "walls", "roof", "roofs", "foundation", "foundations", "column", "columns", "beam", "beams", "slab", "slabs", "chimney", "chimneys"});
    return t;
  }();
  return table;
}
inline std::string roleOfWord(const std::string& raw) {
  std::string w; for (unsigned char c : raw) w += static_cast<char>(std::tolower(c));
  for (const auto& [word, role] : partWords()) if (w == word) return role;
  if (w.size() > 4 && (w.compare(w.size() - 4, 4, "room") == 0)) return "space";            // bedroom, bathroom, storeroom
  if (w.size() > 5 && (w.compare(w.size() - 5, 5, "rooms") == 0)) return "space";
  return "";
}

/**
 * The words a person uses for what a part is, by role name (owner ruling 2026-10-02: NEXA speaks plainly, never "role",
 * "level" or "circulation"): "level" -> "a floor" / "floors". Construction vocabulary, kept here so that the code that
 * talks to a person (amendments, questions) names no building part of its own.
 */
inline std::string plainRoleWords(const std::string& role, bool many) {
  if (role == "level") return many ? "floors" : "a floor";
  if (role == "space") return many ? "rooms" : "a room";
  if (role == "opening") return many ? "openings, like doors or windows" : "an opening, like a door or a window";
  if (role == "circulation") return many ? "ways between floors, like stairs" : "a way between floors, like a staircase";
  if (role == "structural_element") return many ? "solid parts" : "a solid part";
  if (role == "surface") return many ? "coverings, like flooring or siding" : "a covering, like flooring or siding";
  if (role == "equipment") return many ? "equipment" : "a piece of equipment";
  if (role == "mechanism") return many ? "moving parts" : "a moving part";
  if (role == "anatomical_structure") return many ? "parts of a body" : "a part of a body";
  return many ? "parts NEXA has no word for" : "something NEXA has no word for";
}
/** The bare noun for what a part is: "level" -> "floor" / "floors"; "part" / "parts" where there is no better one. */
inline std::string plainRoleNoun(const std::string& role, bool many) {
  if (role == "level") return many ? "floors" : "floor";
  if (role == "space") return many ? "rooms" : "room";
  if (role == "opening") return many ? "openings" : "opening";
  return many ? "parts" : "part";
}
/** A short label for what a part is, for a list a person reads ("Staircase [way between floors]"); empty when there is
 *  no word for it. The role ids themselves ("circulation", "structural_element") are never shown to a person. */
inline std::string plainRoleLabel(const std::string& role) {
  if (role == "level") return "floor";
  if (role == "space") return "room";
  if (role == "opening") return "opening";
  if (role == "circulation") return "way between floors";
  if (role == "structural_element") return "solid part";
  if (role == "surface") return "covering";
  if (role == "equipment") return "equipment";
  if (role == "mechanism") return "moving part";
  if (role == "anatomical_structure") return "body part";
  return {};
}
/**
 * What a room is for, read from its name (inside the home, 2026-10-27): "cook" (kitchen, kitchenette, pantry), "wash"
 * (bathroom, toilet, WC, shower, washroom, lavatory), "sleep" (bedroom, bedrooms), "live" (living room, lounge, hall,
 * drawing room, sitting room, family room), "work" (study, office), "store" (store room, storeroom, utility, garage),
 * "pass" (corridor, hallway, passage, landing); "" when the name says nothing of it. Construction vocabulary - what
 * people do in a room - not a kind of building; the fittings a room gets follow from this word alone.
 */
inline std::string roomPurposeOf(const std::string& name) {
  const std::string n = lower(name);
  auto any = [&](std::initializer_list<const char*> words) { return hasWord(n, words); };
  auto ends = [&](const char* suffix) { const std::string s = suffix; return n.size() >= s.size() && n.compare(n.size() - s.size(), s.size(), s) == 0; };
  if (any({"kitchen", "kitchens", "kitchenette", "pantry", "scullery"})) return "cook";
  if (any({"bathroom", "bathrooms", "bath", "toilet", "toilets", "wc", "shower", "showers", "washroom", "washrooms", "lavatory", "restroom", "ensuite"})) return "wash";
  if (any({"bedroom", "bedrooms", "bed", "nursery", "dormitory"})) return "sleep";
  if (any({"living", "lounge", "lounges", "sitting", "drawing", "family", "hall", "halls", "parlour", "parlor", "dining"})) return "live";
  if (any({"study", "office", "offices", "workroom", "workshop"})) return "work";
  if (any({"store", "storeroom", "storage", "utility", "garage", "larder", "closet"})) return "store";
  if (any({"corridor", "corridors", "hallway", "hallways", "passage", "landing", "lobby", "porch", "verandah", "veranda"})) return "pass";
  if (ends("room") || ends("rooms")) return "live";   // "room 2", "guest room": a room people are in
  return "";
}
/**
 * Whether a washing room's name says people BATHE in it (2026-10-31, the owner's ruling of 2026-10-30, answer 6: "Do not
 * assume whether bathing is included unless the prompt or selected option says so"): bathroom, bath, shower, ensuite. A
 * toilet, a WC, a lavatory, a restroom or a washroom says washing and the WC only; a shower in it is the person's to say.
 */
inline bool roomSaysBathing(const std::string& name) {
  return hasWord(lower(name), {"bathroom", "bathrooms", "bath", "baths", "shower", "showers", "ensuite"});
}

/**
 * The share of its floor a room takes when nobody gave its size (2026-11-07, the owner's run of 17:15: every room was laid
 * out as big as every other, a bathroom as big as a bedroom): the least floor area India's National Building Code 2016
 * (Part 4, clause 5.4) asks of a room of that use, as NEXA-3's validation table carries it (NEXA-3's
 * docs/architecture/validation-and-checks.md, section 1.1, from InfraLens' thumb rules, marked there to be checked against
 * the BIS text; its mapping: the living room is the 9.5 m2 "first" room, bedrooms 7.5 m2): a room people live in 9.5 m2,
 * every other habitable room 7.5 m2, a kitchen 5.0 m2, a bath with a WC 2.8 m2, a WC alone 1.1 m2. Only a weight when a
 * floor is shared out - never a size the room must have - so a floor too small for these builds as before. A room whose
 * use has no least area on this machine (a store, a passage, a name NEXA cannot read) shares as a habitable room.
 */
inline double roomShareOf(const std::string& name) {
  const std::string p = roomPurposeOf(name);
  if (p == "live") return 9.5;
  if (p == "cook") return 5.0;
  if (p == "wash") return roomSaysBathing(name) ? 2.8 : 1.1;
  return 7.5;
}

/**
 * Whether the words say this is a place people LIVE in (inside the home, 2026-10-27): home, house, dwelling,
 * residence, family, flat, apartment, villa, bungalow, cottage, cabin, hostel, "live"/"living". A school, an office
 * or a workshop is not one, and gets no rooms to sleep or cook in assumed for it. What people do, not a category.
 */
inline bool placeToLiveIn(const std::string& text) {
  return hasWord(text, {"home", "homes", "house", "houses", "housing", "dwelling", "dwellings", "residence", "residences", "residential", "family", "families",
                        "flat", "flats", "apartment", "apartments", "villa", "villas", "bungalow", "bungalows", "cottage", "cottages", "cabin", "cabins",
                        "farmhouse", "hostel", "hostels", "household", "live", "living", "lived", "shelter", "sheltering"});
}

/** A name that means the floors themselves, whatever else an answer calls "Floors": "the floors", "both storeys". */
inline bool meansTheLevels(const std::string& phrase);
/** A name for walls: "Walls", "Exterior Walls". */
inline bool namesWalls(const std::string& name) { return hasWord(name, {"wall", "walls"}); }
/** A name for what covers the top of a building: "Roof", "Pitched Roof". */
// "roofing" too, as the builder reads it (storey_planner: a covering named roofing is the roof) - 2026-11-04, the live run of the
// owner's words at 04:46: the model named the roof "Roofing", and "add a balcony" asked where instead of putting it on top
inline bool namesTheTopCovering(const std::string& name) { return hasWord(name, {"roof", "roofs", "roofing"}); }
/** A name for what a building stands on: "Foundation", "Concrete Footings", "Plinth". */
inline bool namesTheGround(const std::string& name) { return hasWord(name, {"foundation", "foundations", "footing", "footings", "plinth"}); }

/** The head word of a name: its last word that is not a number ("ground floor rooms" -> "rooms", "level 3" -> "level"). */
inline std::string headWord(const std::string& name) {
  const auto words = wordsOf(name);
  for (auto it = words.rbegin(); it != words.rend(); ++it) {
    std::string digits; for (char c : *it) { if (std::isdigit(static_cast<unsigned char>(c))) digits += c; else break; }
    const std::string rest = it->substr(digits.size());
    const bool numberOnly = !digits.empty() && (rest.empty() || rest == "st" || rest == "nd" || rest == "rd" || rest == "th");
    if (!numberOnly) return *it;
  }
  return {};
}
/** Whether a name says only what kind of part it is, by the role's own word: its head word is the role's name or its
 *  plain noun ("Interior Spaces", "Rooms" for a space), so it names no kind of its own (2026-10-30). */
inline bool namesOnlyItsRole(const std::string& name, const std::string& role) {
  const std::string head = headWord(name);
  return !head.empty() && (sameWord(role, head) || sameWord(plainRoleNoun(role, false), head));
}

/**
 * "ground floor", "first floor", "2nd storey", "level 3": a storey by its name. The HEAD word must be a storey word:
 * "Ground Floor Rooms" names rooms on the ground floor, not a floor. Until 2026-10-02 any storey word anywhere in the
 * name counted, and NEXA turned the model's correct "space" for "Ground Floor Rooms" into a fourth storey.
 */
inline bool isStoreyName(const std::string& name) {
  if (!storeyOrdinal(name)) return false;
  const std::string w = headWord(name);
  return w == "floor" || w == "floors" || w == "storey" || w == "storeys" || w == "story" || w == "stories" || w == "level" || w == "levels";
}

inline bool meansTheLevels(const std::string& phrase) {
  const std::string w = headWord(phrase);
  return w == "floors" || w == "storeys" || w == "stories" || w == "levels";
}

/**
 * A name made only of floor-structure words, with no number and nothing else - "Floors", "Floor Slabs", "Floor
 * Structure" - names what the floors are made of, not a storey (2026-10-02: a live answer gave its "Floors" the role
 * level beside the Ground Floor and the First Floor the request named). "Mezzanine Floor" or "Floor 3" is not one.
 */
inline bool namesTheFloorStructure(const std::string& name) {
  const auto words = wordsOf(name);
  if (words.empty()) return false;
  for (const auto& w : words) if (w != "floor" && w != "floors" && w != "slab" && w != "slabs" && w != "structure" && w != "structures") return false;
  return true;
}
/** The one word a person can say for that structure; roleOfWord reads it back as a solid part. */
inline std::string floorStructureWord(bool many) { return many ? "slabs" : "slab"; }

}  // namespace nexa::planning::vocabulary
