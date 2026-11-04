// nexa::application::brief - the brief's part of a reply (checkpoint G1 of
// docs/roadmap/NEXA-DESIGN-FROM-ANY-BRIEF-PLAN-2026-10-29.md). One function for the Studio and the CLI.
//
// The request's own reader (request_anchor.hpp) already says the thing asked for, the parts named with "with" and the
// number of levels. The brief reader reads more: the land and its size, the money, the people, which way it faces, a
// road beside it. The reply says each thing once: a brief item the request's reader already says is left out, and so
// is a part the brief reader could not read whose number the request's reader did read ("two-storey" when "storey" is
// not learned yet: the reply already says 2 floors).
#pragma once

#include <cmath>
#include <string>
#include <utility>
#include <vector>

#include "nexa/application/brief.hpp"
#include "nexa/application/request_anchor.hpp"
#include "nexa/knowledge/graph.hpp"

namespace nexa::application::brief {

struct ReplyPart {
  std::vector<std::string> lines;    // what was read that the reply does not already say, in the vocabulary's words
  std::vector<std::string> unread;   // what could not be read and nothing else read either
  // the plot the person gave, its two plan sizes in metres, when the brief says one (2026-10-29, the review: the plot is
  // not the house's footprint; the build's reply holds the house against it). Empty when no plot size was read.
  std::vector<double> site_m;
  bool any() const { return !lines.empty() || !unread.empty(); }
};

/** `readElsewhere`: numbers the rest of NEXA read from the same sentence (the understanding's stated sizes and counts),
 *  so a number the brief reader could not place is never said as not understood when the understanding did read it. */
inline ReplyPart replyPart(const Brief& b, const Vocabulary& v, const RequestAnchor& a, std::vector<double> readElsewhere = {}) {
  ReplyPart out;
  std::vector<double> readByAnchor = std::move(readElsewhere);
  if (a.level_count) readByAnchor.push_back(*a.level_count);
  std::vector<std::pair<std::string, int>> named;   // the parts the request named, by the last word of each, with its count
  for (const auto& p : a.requested_phrases) {
    if (p.kind != RequestedPhrase::Kind::Component) continue;
    const std::string last = p.text.substr(p.text.rfind(' ') == std::string::npos ? 0 : p.text.rfind(' ') + 1);
    named.push_back({detail::singular(last), p.count});
    if (p.count_explicit) readByAnchor.push_back(p.count);
  }
  Brief shown = b; shown.items.clear();
  for (const auto& it : b.items) {
    const Role* r = v.role(it.role);
    if (r && r->request_reads_it_as == "level_count" && a.level_count && *a.level_count == it.count) continue;
    bool same = false;
    if (r && r->has_kinds)
      for (const auto& [word, count] : named)
        if ((word == detail::singular(it.kind) || word == detail::singular(it.about)) && count == it.count) same = true;
    if (!same) shown.items.push_back(it);
  }
  out.lines = lines(shown, v);
  for (const auto& it : b.items) {
    const Role* r = v.role(it.role);
    if (r && r->holds_the_thing && it.values_si.size() == 2 && out.site_m.empty()) out.site_m = it.values_si;
  }
  for (const auto& u : b.unread) {
    bool readElsewhere = false;
    for (double x : u.values) for (double y : readByAnchor) if (std::fabs(x - y) < 1e-9) readElsewhere = true;
    if (!readElsewhere) out.unread.push_back(u.text);
  }
  return out;
}

/** For a sentence NEXA is starting on: what was read, and nothing said as not understood - the understanding has not
 *  had its say yet, so nothing can be called not understood. */
inline ReplyPart replyPart(const std::string& sentence, const Vocabulary& v, const LearnedWords& w) {
  if (!v.loaded()) return {};
  ReplyPart out = replyPart(read(sentence, v, w), v, anchorFor(sentence));
  out.unread.clear();
  return out;
}
/** For a thing NEXA understands: its first sentence, with the floors the person has said since; a number the
 *  understanding read (a stated size, a stated count) is never said as not understood. */
inline ReplyPart replyPart(const nexa::knowledge::PhysicalGraph& g, const Vocabulary& v, const LearnedWords& w) {
  if (!v.loaded() || g.source_prompt.empty()) return {};
  std::vector<double> readElsewhere;
  for (const auto& d : g.dimensions) { readElsewhere.push_back(d.value); readElsewhere.push_back(d.si()); }
  for (const auto& p : g.parts) if (p.count_stated) readElsewhere.push_back(p.count);
  return replyPart(read(g.source_prompt, v, w), v, anchorFor(g), std::move(readElsewhere));
}

}  // namespace nexa::application::brief
