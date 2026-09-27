// nexa::knowledge::adapters — the Building Topology Ontology (BOT) Turtle file already on disk -> predicate definitions.
//
// WHAT THIS SOURCE IS, AND WHAT IT IS NOT (N7A.2R). BOT is a VOCABULARY. It defines what relations like
// `bot:hasSubElement` and `bot:hasStorey` mean. It states nothing about any kind of thing: it never says a dwelling has
// walls, and it never says a window is hosted by a wall. Every claim this adapter makes is therefore a
// `PredicateDefinition` with the subject `*`, which by the claim contract can neither propose a part nor fail an
// answer. The earlier source study credited BOT with dwelling facts; it has none, and the v2 matrix records that.
//
// PINNED, from the retrieved file itself:
//   version   owl:versionInfo "0.3.2", owl:versionIRI <https://w3id.org/bot-0.3.2>, modified 2020-07-31
//   licence   dcterms:license <https://creativecommons.org/licenses/by/1.0/> - CC BY 1.0, attribution required
//   term      bot:hasSubElement is vs:term_status "stable"; bot:hostsElement is owl:deprecated true
//
// AND THE SEMANTIC CAVEAT THAT MATTERS. `bot:hasSubElement` is documented as "Relation between two building elements,
// either one element hosting another (e.g. a wall hosts a window) OR a subcomposition of a building element into
// smaller parts". It conflates hosting with part-of. NEXA's `opens_through` is the hosting half only, so the two are
// not interchangeable, and that comment is carried onto every claim as a known limitation rather than smoothed away.
//
// Nothing here fetches. It reads the Turtle document a read-only probe already saved.
#pragma once

#include <algorithm>
#include <cctype>
#include <string>
#include <vector>

#include "nexa/knowledge/claims.hpp"

namespace nexa::knowledge::adapters {

namespace bot_detail {

inline std::string trim(const std::string& s) {
  size_t a = 0, b = s.size();
  while (a < b && std::isspace(static_cast<unsigned char>(s[a]))) ++a;
  while (b > a && std::isspace(static_cast<unsigned char>(s[b - 1]))) --b;
  return s.substr(a, b - a);
}
/** The text between the first pair of double quotes on the line, or "". */
inline std::string quoted(const std::string& line) {
  const auto a = line.find('"'); if (a == std::string::npos) return "";
  const auto b = line.find('"', a + 1); if (b == std::string::npos) return "";
  return line.substr(a + 1, b - a - 1);
}
/** `bot:hasSubElement` -> has_sub_element. */
inline std::string snake(const std::string& term) {
  std::string out;
  for (size_t i = 0; i < term.size(); ++i) {
    const unsigned char c = static_cast<unsigned char>(term[i]);
    if (std::isupper(c)) { if (!out.empty()) out += '_'; out += static_cast<char>(std::tolower(c)); }
    else out += term[i];
  }
  return out;
}
/** The BOT term named on a line such as "bot:hasStorey a owl:ObjectProperty ;", or "". */
inline std::string termOn(const std::string& line, const char* marker) {
  const auto at = line.find(marker); if (at == std::string::npos) return "";
  const auto b = line.rfind("bot:", at); if (b == std::string::npos) return "";
  std::string t = trim(line.substr(b + 4, at - b - 4));
  if (t.empty() || t.find(' ') != std::string::npos) return "";
  return t;
}
/** The local name of a `bot:Element` / `bot:Zone` object on a line, lower-cased: "element", "zone", "storey". */
inline std::string localName(const std::string& line, const char* predicate) {
  const auto at = line.find(predicate); if (at == std::string::npos) return "";
  const auto b = line.find("bot:", at); if (b == std::string::npos) return "";
  std::string t;
  for (size_t i = b + 4; i < line.size() && (std::isalnum(static_cast<unsigned char>(line[i])) || line[i] == '_'); ++i) t += line[i];
  for (auto& c : t) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  return t;
}

}  // namespace bot_detail

/**
 * Reads the BOT Turtle document. The document arrives as one JSON object holding the file's text under "text", because
 * the adapter interface passes parsed documents and Turtle is not JSON; `readTurtle` is the direct entry point.
 */
class BotOntologyAdapter final : public ISourceAdapter {
 public:
  /** `hash` is computed by the caller over the retrieved bytes; `retrieved_utc` is when the probe saved them. */
  BotOntologyAdapter(std::string hash, std::string retrieved_utc) : hash_(std::move(hash)), retrieved_(std::move(retrieved_utc)) {}

  /** The version and licence read out of the document itself; empty until readTurtle has run. */
  const std::string& declaredVersion() const { return version_; }
  const std::string& declaredLicence() const { return licence_; }

  SourceDescriptor descriptor() const override {
    SourceDescriptor d;
    d.name = "bot";
    d.licence = licence_.empty() ? "unread - the document's own dcterms:license line must be read before any claim is made" : licence_;
    d.url = "https://w3id.org/bot";
    d.version = version_.empty() ? "unread" : version_;
    d.hash = hash_; d.retrieved_utc = retrieved_;
    d.capabilities = {SourceCapability::Spatial, SourceCapability::Structural};
    d.known_limitations = {
        "BOT is a vocabulary: it defines what a relation means and states NO fact about any kind of thing",
        "it says nothing about a dwelling, a wall, a door or a window, and can never make a completeness gate pass",
        "bot:hasSubElement conflates hosting (a wall hosts a window) with subcomposition (a unit has a fan as a part)",
        "bot:hostsElement was deprecated in favour of bot:hasSubElement and is not ingested"};
    return d;
  }

  std::vector<RawClaim> read(const std::vector<std::pair<std::string, Json>>& documents, std::vector<std::string>& problems) const override {
    std::vector<RawClaim> out;
    for (const auto& [file, doc] : documents) {
      if (!doc.is_object() || !doc.contains("text") || !doc.at("text").is_string()) { problems.push_back(file + ": not a Turtle document wrapped as {\"text\": ...}; skipped"); continue; }
      const auto claims = readTurtle(doc.at("text").get<std::string>(), problems);
      out.insert(out.end(), claims.begin(), claims.end());
    }
    return out;
  }

  /** The direct entry point: the Turtle text as retrieved. Sets the declared version and licence as a side effect. */
  std::vector<RawClaim> readTurtle(const std::string& turtle, std::vector<std::string>& problems) const {
    namespace bd = bot_detail;
    std::vector<std::string> lines; { std::string cur; for (char c : turtle) { if (c == '\n') { lines.push_back(cur); cur.clear(); } else if (c != '\r') cur += c; } if (!cur.empty()) lines.push_back(cur); }

    // 1. the document's own version and licence. A claim is made only after both are read.
    for (const auto& l : lines) {
      if (version_.empty() && l.find("owl:versionInfo") != std::string::npos) version_ = bd::quoted(l);
      if (licence_.empty() && l.find("dcterms:license") != std::string::npos) {
        const auto a = l.find('<'), b = l.find('>', a == std::string::npos ? 0 : a);
        if (a != std::string::npos && b != std::string::npos) licence_ = l.substr(a + 1, b - a - 1);
      }
    }
    if (version_.empty()) problems.push_back("the document states no owl:versionInfo: the version cannot be pinned, so nothing is ingested");
    if (licence_.empty()) problems.push_back("the document states no dcterms:license: the licence cannot be established, so nothing is ingested");
    if (version_.empty() || licence_.empty()) return {};

    // 2. every object property, with its domain, range, status and English comment
    struct Term { std::string domain, range, status, comment; bool deprecated = false, is_object_property = false; };
    std::vector<std::pair<std::string, Term>> terms;
    auto find = [&](const std::string& n) -> Term* { for (auto& [k, v] : terms) if (k == n) return &v; return nullptr; };

    std::string open;
    for (const auto& raw : lines) {
      const std::string l = bd::trim(raw);
      const std::string declared = bd::termOn(l, " a owl:ObjectProperty");
      if (!declared.empty()) { if (!find(declared)) terms.push_back({declared, Term{}}); find(declared)->is_object_property = true; open = declared; continue; }
      if (!open.empty()) {
        Term* t = find(open);
        if (t) {
          if (l.find("rdfs:domain") != std::string::npos) t->domain = bd::localName(l, "rdfs:domain");
          else if (l.find("rdfs:range") != std::string::npos) t->range = bd::localName(l, "rdfs:range");
          else if (l.find("vs:term_status") != std::string::npos) t->status = bd::quoted(l);
          else if (l.find("owl:deprecated") != std::string::npos && l.find("true") != std::string::npos) t->deprecated = true;
        }
        if (!l.empty() && l.back() == '.') open.clear();
      }
      // comments are stated in their own blocks further down the document
      const std::string commented = bd::termOn(l, " rdfs:comment");
      if (!commented.empty()) { if (!find(commented)) terms.push_back({commented, Term{}}); open = commented; }
    }
    // the English comment of each term, wherever it sits
    for (size_t i = 0; i < lines.size(); ++i) {
      const std::string t = bd::termOn(bd::trim(lines[i]), " rdfs:comment");
      if (t.empty()) continue;
      for (size_t k = i; k < lines.size() && k < i + 40; ++k) {
        if (lines[k].find("\"@en") == std::string::npos) { if (k > i && bd::trim(lines[k]).find("bot:") == 0) break; continue; }
        Term* term = find(t); if (term && term->comment.empty()) term->comment = bd::quoted(lines[k]);
        break;
      }
    }

    // 3. the claims: one per stable, non-deprecated object property
    std::vector<RawClaim> out;
    for (const auto& [term, t] : terms) {
      // a class (bot:Zone, bot:Building) is named in the document but is not a relation; it is not a claim and not a note
      if (!t.is_object_property) continue;
      if (t.deprecated) { problems.push_back("bot:" + term + " is owl:deprecated in " + version_ + "; not ingested"); continue; }
      if (t.status != "stable") { problems.push_back("bot:" + term + " is vs:term_status \"" + (t.status.empty() ? std::string("unstated") : t.status) + "\"; only stable terms are ingested"); continue; }
      RawClaim c;
      c.source = "bot";
      c.subject = "*";                                   // a definition is about no kind of thing
      c.predicate = "relation:" + bd::snake(term);
      c.part_a = t.domain.empty() ? "thing" : t.domain;
      c.object = t.range.empty() ? "thing" : t.range;
      c.object_id = "bot:" + term;
      c.claim_class = ClaimClass::PredicateDefinition;
      c.scope = "definition";
      c.confidence = 0.95;
      c.document_url = "https://w3id.org/bot-" + version_;
      c.known_limitations = {"a definition of a relation, not a statement about any kind of thing"};
      if (!t.comment.empty()) c.known_limitations.push_back("BOT " + version_ + " defines it as: " + t.comment);
      out.push_back(c);
    }
    if (out.empty()) problems.push_back("no stable object property was read: the document is not the BOT vocabulary this adapter expects");
    return out;
  }

 private:
  std::string hash_, retrieved_;
  mutable std::string version_, licence_;
};

}  // namespace nexa::knowledge::adapters
