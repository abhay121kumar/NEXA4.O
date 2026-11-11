// nexa::application::brief - what a brief asks the design to hold, kept as facts with who gave each (2026-10-30, the
// owner's second brief and direction of 12:10: gather the information, keep it in relation form, then decide everything).
//
// brief.hpp reads every number of a sentence with its unit and what it is about. This file keeps, from that reading, what
// the design is decided from that the sentence's own reader (request_anchor.hpp) does not already hold:
//   - occupied spaces of a kind and how many ("3 BHK": three of one kind, one each of two more), each with the other names
//     its meaning gives that kind, so a space the answer calls by one of them is counted as it;
//   - how many storeys a word means, for a sentence whose own reader reads no number of storeys ("two-storey" is said once,
//     by that reader);
//   - who gave each meaning: a document (its publisher, title and link, and its own sentence) or NEXA's model (marked as
//     the model's and not checked by a person), and a second meaning a source gives, so the person can choose it;
//   - (checkpoint D, 2026-10-30) how the kinds of space stand to each other, typed as the knowledge layer's stored
//     relations, and everything else the brief says - who it is for, the money, the land, a road, which way it faces - as
//     typed facts with the person's words and who gave each meaning, so nothing read is lost between the reading and the
//     design's record.
// Which role is which comes from the vocabulary's data (design_reads_it_as, request_reads_it_as), never from a word written
// here; this file is scanned by qa/tools/check-no-domain-literals.py with brief.hpp.
#pragma once

#include <algorithm>
#include <string>
#include <vector>

#include "nexa/application/brief.hpp"
#include "nexa/application/request_anchor.hpp"
#include "nexa/knowledge/graph.hpp"

namespace nexa::application::brief {

/** What `sentence` asks the design to hold, read with `v` and the meanings in `w`, and what else it says that bounds the
 *  design (checkpoint D, 2026-10-30: who it is for, the money, the land, a road, which way it faces - typed, each with the
 *  person's words and who gave the meaning), and how the kinds of space it names stand to each other. Empty when nothing
 *  was read. */
inline nexa::knowledge::BriefRead briefRead(const std::string& sentence, const Vocabulary& v, const LearnedWords& w) {
  nexa::knowledge::BriefRead out;
  if (!v.loaded() || sentence.empty()) return out;
  const Brief b = read(sentence, v, w);
  for (const auto& it : b.items) {
    const Role* r = v.role(it.role);
    if (!r) continue;
    // the word whose meaning this is: the person's own word ("bhk"), the same for every kind that word brings
    const WordMeaning* meaning = w.find(it.read_as.empty() ? it.about : it.read_as);
    const bool space = !r->design_reads_it_as.empty() && r->has_kinds && !it.kind.empty();
    const bool levels = r->request_reads_it_as == "level_count";
    // the plot it stands in, its two plan sizes in metres (checkpoint G): the role that holds the thing, as the data says
    if (r->holds_the_thing && it.values_si.size() == 2 && out.site_m.empty()) out.site_m = it.values_si;
    // the architectural language a word names (2026-11-05): the style the design is built in, with who gave the reading
    if (r->request_reads_it_as == "style" && !it.kind.empty()) {
      if (out.style.empty()) {
        out.style = it.kind; out.style_word = it.about; out.style_said = it.said; out.style_by = it.meaning_by;
        if (meaning) out.style_source = meaning->source;
      }
      continue;
    }
    if (!space && !levels && !it.from_also) {
      // what else the brief says, kept as it was read: the role, the values, the person's words, who gave the meaning
      nexa::knowledge::BriefFact f;
      f.role = it.role; f.said = it.said; f.word = it.about; f.meaning_by = it.meaning_by; f.measure = it.measure; f.kind = it.kind; f.count = it.count;
      if (meaning) { f.source = meaning->source; f.quote = meaning->quote; }
      f.amount = it.amount; f.currency = it.currency; f.currency_said = it.currency_said; f.currency_basis = it.currency_basis; f.bound = it.bound;
      f.values_said = it.values_said; f.values_si = it.values_si; f.unit_said = it.unit_said; f.unit_missing = it.unit_missing;
      f.side = it.side; f.direction = it.direction; f.bearing = it.bearing; f.read_as = it.read_as; f.written_out_of = it.written_out_of;
      out.facts.push_back(f);
      continue;
    }
    if (it.count <= 0) continue;
    if (space) {
      nexa::knowledge::BriefSpace s;
      s.kind = it.kind; s.count = it.count; s.said = it.said; s.word = it.about; s.meaning_by = it.meaning_by; s.count_basis = it.count_basis;
      if (meaning) { s.source = meaning->source; s.quote = meaning->quote; }
      s.names.push_back(it.kind);
      // the other names the meaning of the kind's own word gives it ("hall": a document's other name for it)
      if (const WordMeaning* kind = w.find(it.kind))
        for (const auto& n : kind->same_as) if (std::find(s.names.begin(), s.names.end(), n) == s.names.end()) s.names.push_back(n);
      // one kind said twice ("3 BHK with three of them") is one ask: the larger number, never the sum
      auto same = std::find_if(out.spaces.begin(), out.spaces.end(), [&](const nexa::knowledge::BriefSpace& x) { return x.kind == s.kind; });
      if (same == out.spaces.end()) out.spaces.push_back(s);
      else if (s.count > same->count) *same = s;
      continue;
    }
    // a number of storeys the sentence's own reader reads already ("two-storey") is said once, there (request_anchor.hpp)
    if (r->request_reads_it_as == "level_count" && out.level_count == 0 && !anchorFor(sentence).level_count) {
      out.level_count = it.count; out.level_word = it.about; out.level_said = it.said; out.level_by = it.meaning_by;
      if (meaning) { out.level_source = meaning->source; out.level_quote = meaning->quote; out.level_other = meaning->other_meaning; out.level_other_source = meaning->other_source; }
    }
  }
  // how the kinds of space stand to each other, as the relation words said it, in the stored relation's own direction
  for (const auto& x : b.relations) {
    nexa::knowledge::BriefRelation r;
    r.predicate = x.predicate; r.from = x.from; r.to = x.to; r.denied = x.denied; r.shares_wall = x.shares_wall;
    r.said = x.said; r.words = x.words; r.source = x.source; r.basis = x.basis; r.says = relationLine(x);
    out.relations.push_back(r);
  }
  // where it is built, when the brief names a listed place (checkpoint E); a town said with it stays in the words said
  if (!b.place.empty()) {
    out.place.name = b.place.name; out.place.in = b.place.in; out.place.said = b.place.said;
    const auto title = v.places.source_titles.find(b.place.source);
    out.place.source = title == v.places.source_titles.end() ? b.place.source : title->second;
  }
  return out;
}

/** Where it is built, when the person's sentence answers that (checkpoint E, 2026-10-30): a listed place it names, and nothing
 *  else NEXA reads as a change to the thing ("Bhubaneswar, Odisha", "it will be built in Kerala" - the amendment reader,
 *  on a copy of `g`, applies nothing). Empty when the sentence names no listed place, or asks for a change as well: then
 *  it is read as that change, as before. */
inline nexa::knowledge::BriefPlace placeAnswer(const std::string& sentence, const nexa::knowledge::PhysicalGraph& g, const Vocabulary& v,
                                               const nexa::application::BuiltSizes* built = nullptr) {
  nexa::knowledge::BriefPlace out;
  const place::PlaceRead where = place::placeIn(sentence, v.places);
  if (where.empty()) return out;
  nexa::knowledge::PhysicalGraph copy = g;
  if (nexa::application::amendUnderstanding(copy, sentence, built).applied) return out;
  out.name = where.name; out.in = where.in; out.said = sentence;
  const auto title = v.places.source_titles.find(where.source);
  out.source = title == v.places.source_titles.end() ? where.source : title->second;
  return out;
}

}  // namespace nexa::application::brief
