// nexa::application — bounded relation completion (N7R.2).
//
// THE GAP IT CLOSES. After the passes land, some relations the structure needs are simply not said. Four 7B runs of the
// frozen home never once stated which part hosts an opening, and every chain of what carries the first floor stopped
// one hop down. Until now the product either left the gap or, worse, filled it by rewriting a touching relation into a
// hosting one. Neither is acceptable: the first loses the thing, the second invents it.
//
// THE RULE. For every relation slot the answer leaves open (relations.hpp: openRelationQuestions), ask the model ONE
// bounded question about exactly that slot, and nothing else:
//
//   * the ids it may answer with are an ENUMERATION taken from the accepted graph - no free-form ids, no new parts,
//     no coordinates;
//   * `unknown` is always an allowed answer, and it is an honest one;
//   * one attempt, then at most one repair that names the problem with the first answer;
//   * every accepted relation carries provenance: the model said it, in a bounded question, at attempt N;
//   * the original answer is preserved - nothing the model said before is removed or rewritten, and `attached_to`
//     or `intersects` is never turned into `opens_through` by anyone but the model answering this question;
//   * an answer that names an id outside the enumeration, or that contradicts a relation already in the graph, is
//     REJECTED whole and named; an inverted word (the opening "hosts" the wall) is rejected as inverted, not flipped.
//
// The instructions are domain-neutral. They describe what an aperture, a host and a load path are; they do not name any
// kind of thing, and they carry no example from a building.
#pragma once

#include <algorithm>
#include <functional>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "nexa/foundation/serialization.hpp"
#include "nexa/knowledge/graph.hpp"
#include "nexa/knowledge/relations.hpp"

namespace nexa::application {

using nexa::foundation::Json;
using nexa::knowledge::PhysicalGraph;
using nexa::knowledge::PhysicalRelation;
using nexa::knowledge::Provenance;
using nexa::knowledge::RelationQuestion;
using nexa::knowledge::RelationType;

/** One bounded question, ready to send: what the model is told, what it is given, and the schema its answer must fit. */
struct BoundedRelationRequest {
  RelationQuestion question;
  std::string instruction, user_message;
  Json schema;
  int attempt = 1;
};

namespace relation_completion_detail {

inline Json enumOf(const std::vector<std::string>& ids, bool with_unknown) {
  Json e = Json::array(); for (const auto& id : ids) e.push_back(id); if (with_unknown) e.push_back("unknown");
  return Json{{"type", "string"}, {"enum", e}};
}
inline std::string list(const std::vector<std::string>& ids) { std::string s; for (const auto& id : ids) { if (!s.empty()) s += ", "; s += id; } return s; }
inline const char* kindName(RelationQuestion::Kind k) {
  return k == RelationQuestion::Kind::Hosting ? "hosting" : k == RelationQuestion::Kind::LoadPath ? "load path" : "realisation";
}

}  // namespace relation_completion_detail

/**
 * The question as the model receives it. `previous_problem` is non-empty on the one repair attempt and names what was
 * wrong with the first answer, in ordinary words.
 */
inline BoundedRelationRequest composeRelationQuestion(const PhysicalGraph& g, const RelationQuestion& q, int attempt = 1, const std::string& previous_problem = {}) {
  namespace d = relation_completion_detail;
  BoundedRelationRequest r; r.question = q; r.attempt = attempt;
  const auto* subject = g.part(q.subject);
  const std::string subjectName = subject ? subject->name : q.subject;
  auto nameOf = [&](const std::string& id) { const auto* p = g.part(id); return id + (p && p->name != id ? " (" + p->name + ")" : ""); };
  std::string ids; for (const auto& id : q.allowed_ids) ids += "  " + nameOf(id) + "\n";

  if (q.kind == RelationQuestion::Kind::Hosting) {
    r.instruction =
        "You are given one part of a physical thing and, by id, the parts it touches. Say which of them, if any, this part "
        "is an aperture in. A part set into another so that it passes through it opens_through that host. A part fixed onto "
        "another's surface without passing through it is mounted_on it. If neither holds, or you cannot tell, answer unknown. "
        "Use only the ids you are given. Reply with the JSON document and nothing else.";
    r.user_message = "The thing: " + (g.requested_subject.empty() ? g.subject : g.requested_subject) + ".\nThe part: " + nameOf(q.subject) + ".\nThe parts it touches, by id:\n" + ids;
    r.schema = Json{{"type", "object"}, {"additionalProperties", false}, {"required", Json::array({"host", "relation"})},
                    {"properties", Json{{"host", d::enumOf(q.allowed_ids, true)},
                                        {"relation", Json{{"type", "string"}, {"enum", Json::array({"opens_through", "mounted_on", "unknown"})}}}}}};
  } else {
    r.instruction =
        "You are given a part of a physical thing, the part at the bottom that everything finally rests on, and, by id, the "
        "parts in between. List, from the given part downward, the parts that carry it in turn, each resting on the next, "
        "stopping before the bottom part. If the given part rests directly on the bottom, give an empty list. If you cannot "
        "tell, give the single entry unknown. Use only the ids you are given. Reply with the JSON document and nothing else.";
    r.user_message = "The thing: " + (g.requested_subject.empty() ? g.subject : g.requested_subject) + ".\nThe part: " + nameOf(q.subject) + ".\nThe bottom: " + nameOf(q.required_destination)
                   + ".\nThe parts in between, by id:\n" + ids;
    r.schema = Json{{"type", "object"}, {"additionalProperties", false}, {"required", Json::array({"chain"})},
                    {"properties", Json{{"chain", Json{{"type", "array"}, {"minItems", 0}, {"maxItems", static_cast<int>(q.allowed_ids.size())}, {"items", d::enumOf(q.allowed_ids, true)}}}}}};
  }
  if (!previous_problem.empty()) {
    r.instruction = std::string("Your previous answer to this question could not be accepted. Answer only this question, correcting it. ") + r.instruction;
    r.user_message = "Attempt 2 of 2. The problem with your previous answer: " + previous_problem + "\n" + r.user_message;
  }
  return r;
}

/** What happened to one answer. */
struct RelationAnswerOutcome {
  bool accepted = false;                 // relations entered the graph
  bool unresolved = false;               // the model said unknown, or nothing usable came back
  std::vector<PhysicalRelation> added;   // exactly what entered, with provenance
  std::vector<std::string> problems;     // why an answer was refused, in ordinary words; a repair names the first
  std::string how;
};

/**
 * Applies one answer to the graph, or refuses it whole. Never removes or rewrites an existing relation. Every relation
 * it adds is stamped with the question that produced it.
 */
inline RelationAnswerOutcome applyRelationAnswer(PhysicalGraph& g, const RelationQuestion& q, const Json& answer, int attempt = 1) {
  namespace d = relation_completion_detail;
  using nexa::knowledge::specOf;
  RelationAnswerOutcome o;
  const std::string stamp = std::string("bounded relation completion (") + d::kindName(q.kind) + "), attempt " + std::to_string(attempt);
  auto allowed = [&](const std::string& id) { return std::find(q.allowed_ids.begin(), q.allowed_ids.end(), id) != q.allowed_ids.end(); };
  auto exists = [&](const PhysicalRelation& r) {
    const auto e = nexa::knowledge::canonicalEdge(r);
    for (const auto& x : g.relationships) if (nexa::knowledge::canonicalEdge(x) == e) return true;
    return false;
  };
  if (!answer.is_object()) { o.problems.push_back("the answer was not an object"); return o; }

  std::vector<PhysicalRelation> proposed;
  if (q.kind == RelationQuestion::Kind::Hosting) {
    const std::string host = answer.value("host", ""), word = answer.value("relation", "");
    if (host == "unknown" || word == "unknown") { o.unresolved = true; o.how = "the model could not say what hosts '" + q.subject + "'"; return o; }
    if (!allowed(host)) { o.problems.push_back("'" + host + "' is not one of the parts '" + q.subject + "' touches (" + d::list(q.allowed_ids) + ")"); return o; }
    if (word == "mounted_on") {
      PhysicalRelation r; r.from = q.subject; r.to = host; r.type = RelationType::AttachedTo; r.provenance = Provenance::ModelInferred; r.source = stamp;
      r.note = "the model says '" + q.subject + "' is fixed onto '" + host + "', not through it; its hosting stays open";
      if (!exists(r)) proposed.push_back(r);
      // the attachment is a true relation and enters the graph, but the QUESTION - what hosts this opening - is not
      // answered by it, so the outcome is unresolved, with the attachment recorded
      o.unresolved = true; o.how = "'" + q.subject + "' is mounted on '" + host + "' and passes through nothing; the attachment is recorded and the hosting question stays open, honestly";
    } else {
      // any other word goes through the vocabulary; an inverted word is refused, never flipped
      auto c = nexa::knowledge::canonicalRelation(word);
      if (!c || c->first != RelationType::OpensThrough) { o.problems.push_back("'" + word + "' is not a hosting relation"); return o; }
      if (c->second) { o.problems.push_back("'" + word + "' says '" + q.subject + "' hosts '" + host + "', which is inverted for an aperture; rejected rather than flipped"); return o; }
      PhysicalRelation r; r.from = q.subject; r.to = host; r.type = RelationType::OpensThrough; r.provenance = Provenance::ModelInferred; r.source = stamp;
      r.note = "asked which touching part '" + q.subject + "' is an aperture in; the model answered '" + host + "'";
      if (!exists(r)) proposed.push_back(r);
      o.how = "'" + q.subject + "' opens through '" + host + "', by the model's own answer to a bounded question";
    }
  } else {
    if (!answer.contains("chain") || !answer.at("chain").is_array()) { o.problems.push_back("the answer has no chain"); return o; }
    std::vector<std::string> chain; for (const auto& x : answer.at("chain")) if (x.is_string()) chain.push_back(x.get<std::string>());
    if (std::find(chain.begin(), chain.end(), "unknown") != chain.end()) { o.unresolved = true; o.how = "the model could not say what carries '" + q.subject + "' down to '" + q.required_destination + "'"; return o; }
    std::set<std::string> seen;
    for (const auto& id : chain) {
      if (!allowed(id)) { o.problems.push_back("'" + id + "' is not one of the parts the chain may pass through (" + d::list(q.allowed_ids) + ")"); return o; }
      if (!seen.insert(id).second) { o.problems.push_back("'" + id + "' appears twice in the chain"); return o; }
    }
    std::string prev = q.subject;
    for (const auto& id : chain) { PhysicalRelation r; r.from = id; r.to = prev; r.type = RelationType::Supports; r.provenance = Provenance::ModelInferred; r.source = stamp; r.note = "asked what carries '" + q.subject + "' down to '" + q.required_destination + "'"; if (!exists(r)) proposed.push_back(r); prev = id; }
    { PhysicalRelation r; r.from = q.required_destination; r.to = prev; r.type = RelationType::Supports; r.provenance = Provenance::ModelInferred; r.source = stamp; r.note = "the bottom of the chain the model gave for '" + q.subject + "'"; if (!exists(r)) proposed.push_back(r); }
    o.how = "'" + q.subject + "' is carried by " + (chain.empty() ? "'" + q.required_destination + "' directly" : d::list(chain) + " and then '" + q.required_destination + "'") + ", by the model's own answer to a bounded question";
  }

  // a proposed relation that contradicts one already stated is refused whole: nothing existing is touched
  { std::vector<PhysicalRelation> trial = g.relationships; trial.insert(trial.end(), proposed.begin(), proposed.end());
    const auto rep = nexa::knowledge::normalizeRelations(trial);
    for (const auto& rejected : rep.rejected) for (const auto& p : proposed)
      if (rejected.from == p.from && rejected.to == p.to && rejected.type == p.type) {
        o.problems.push_back(std::string(specOf(p.type).stored) + "(" + p.from + ", " + p.to + ") contradicts a relation already in the answer: " + (rep.contradictions.empty() ? "" : rep.contradictions.front()));
        o.added.clear(); return o;
      } }
  for (const auto& p : proposed) { g.relationships.push_back(p); o.added.push_back(p); }
  // accepted means the QUESTION was answered; an unresolved outcome may still have recorded a true relation (mounted_on)
  o.accepted = !o.unresolved && (!o.added.empty() || (proposed.empty() && q.kind == RelationQuestion::Kind::Hosting));
  return o;
}

/** The whole round: every open question, one attempt each, at most one repair, everything recorded. */
struct RelationCompletionReport {
  int asked = 0, accepted = 0, repaired = 0, unresolved = 0, unanswered = 0;
  std::vector<Json> outcomes;
  std::vector<std::string> lines() const { std::vector<std::string> out; for (const auto& o : outcomes) out.push_back(o.value("how", "")); return out; }
  Json toJson() const { return Json{{"asked", asked}, {"accepted", accepted}, {"repaired", repaired}, {"unresolved", unresolved}, {"unanswered", unanswered}, {"outcomes", outcomes}}; }
};

/**
 * `ask` sends one bounded request and returns the parsed answer, or nothing when the model failed or is absent. The
 * questions are computed once, up front, so the round is one bounded pass and never a loop.
 */
inline RelationCompletionReport completeRelations(PhysicalGraph& g, const std::function<std::optional<Json>(const BoundedRelationRequest&)>& ask, int max_repairs = 1) {
  RelationCompletionReport report;
  const auto questions = nexa::knowledge::openRelationQuestions(g);
  for (const auto& q : questions) {
    // Which thing constitutes a storey's floor is not asked of the model here. It is carried on the plan as a ranked
    // question and settled by the selected provider as a recorded ProviderAssumption (or, one day, stated by the
    // person). Sending it through this round would have composed it as a load-path question - a different question -
    // and recorded the answer as the model's understanding. Neither is true, so it is not asked.
    if (q.kind == RelationQuestion::Kind::Realisation) continue;
    ++report.asked;
    Json record{{"kind", relation_completion_detail::kindName(q.kind)}, {"subject", q.subject}, {"allowed", q.allowed_ids}, {"destination", q.required_destination}, {"why", q.why}, {"attempts", Json::array()}};
    std::string problem; bool settled = false;
    for (int attempt = 1; attempt <= 1 + max_repairs && !settled; ++attempt) {
      const auto req = composeRelationQuestion(g, q, attempt, problem);
      const auto answer = ask(req);
      if (!answer) {
        record["attempts"].push_back(Json{{"attempt", attempt}, {"answer", nullptr}, {"result", "no answer"}});
        ++report.unanswered; record["how"] = "asked what " + std::string(q.kind == RelationQuestion::Kind::Hosting ? "hosts" : "carries") + " '" + q.subject + "'; the model gave no answer, so it stays open";
        g.uncertainties.push_back("open question: " + q.why + "; asked with the choice of " + relation_completion_detail::list(q.allowed_ids) + ", and the model gave no answer");
        settled = true; break;
      }
      const auto o = applyRelationAnswer(g, q, *answer, attempt);
      Json a{{"attempt", attempt}, {"answer", *answer}, {"accepted", o.accepted}, {"unresolved", o.unresolved}, {"problems", o.problems}};
      Json added = Json::array(); for (const auto& r : o.added) added.push_back({{"from", r.from}, {"type", nexa::knowledge::name(r.type)}, {"to", r.to}, {"provenance", nexa::knowledge::name(r.provenance)}, {"source", r.source}});
      a["added"] = added; record["attempts"].push_back(a);
      if (o.unresolved) { ++report.unresolved; record["how"] = o.how;
                          g.uncertainties.push_back("open question: " + q.why + (o.added.empty() ? "; asked, and the model said it could not tell" : "; asked, and the model said it is fixed on but not through; the attachment is recorded")); settled = true; }
      else if (o.accepted) { ++report.accepted; if (attempt > 1) ++report.repaired; record["how"] = o.how; settled = true; }
      else if (attempt <= max_repairs) { problem = o.problems.empty() ? "the answer could not be used" : o.problems.front(); }
      else { ++report.unresolved; record["how"] = "asked twice; the last answer was refused: " + (o.problems.empty() ? std::string("unusable") : o.problems.front()) + "; it stays open";
             g.uncertainties.push_back("open question: " + q.why + "; asked twice, and neither answer could be accepted: " + (o.problems.empty() ? std::string("unusable") : o.problems.front())); settled = true; }
    }
    report.outcomes.push_back(record);
  }
  return report;
}

}  // namespace nexa::application
