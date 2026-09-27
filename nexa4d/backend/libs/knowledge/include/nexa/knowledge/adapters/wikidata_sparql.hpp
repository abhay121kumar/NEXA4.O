// nexa::knowledge::adapters — Wikidata SPARQL results (already on disk) -> raw claims.
//
// N7A.2R: every claim this adapter makes is EXISTENTIAL - "a house has a door" means some or most houses do. Its
// claims are therefore CandidateComponent (part-whole) and Taxonomy (subclass): they may propose parts to the model and
// may never make a completeness gate pass. Nothing here is a normative requirement.
//
// Reads the documents the read-only coverage probe saved (tools/validation/knowledge-coverage-probe.py): an entity
// search (`wikidata-items.json`) and, per item, `wikidata-<Q>-has-part.json` (P527 direct), `-inherited-has-part.json`
// (P527 on a superclass, via P279+), `-part-of.json` (reverse P361) and `-subclass.json` (P279: the classes the source
// itself declares for this thing). The subclass document is what lets N7K refuse a part inherited through a class the
// source never put this thing under - the route by which `quark or lepton` reached a list of house parts. Wikidata is CC0. The source is declared fit for
// TAXONOMY and PART-WHOLE knowledge only: it says a house has a door; it never says the door opens through a wall or
// that the first floor's load reaches the foundation. So a pack built from it can raise part expectations and no
// structural gate - and that is exactly what the probe found (6 of 7 parts, 0 of 4 relations).
//
// Nothing here fetches. Building a runtime pack from these documents is a decision for the owner (the CLI's
// `nexa pack-build wikidata <dir> <out.json>` does the mechanical part); the tests use the saved documents as fixtures.
#pragma once

#include <map>
#include <string>
#include <vector>

#include "nexa/knowledge/claims.hpp"

namespace nexa::knowledge::adapters {

class WikidataSparqlAdapter final : public ISourceAdapter {
 public:
  /** `version` and `retrieved_utc` describe the probe that saved the documents; `hash` is computed by the caller over them. */
  WikidataSparqlAdapter(std::string version, std::string hash, std::string retrieved_utc) : version_(std::move(version)), hash_(std::move(hash)), retrieved_(std::move(retrieved_utc)) {}

  SourceDescriptor descriptor() const override {
    SourceDescriptor d;
    d.name = "wikidata"; d.licence = "CC0 1.0 (https://www.wikidata.org/wiki/Wikidata:Licensing)"; d.url = "https://query.wikidata.org/sparql";
    d.version = version_; d.hash = hash_; d.retrieved_utc = retrieved_;
    d.capabilities = {SourceCapability::TaxonomyOnly, SourceCapability::PartWhole};
    d.known_limitations = {"part-whole statements only: no ordering, support, hosting or dimension", "labels are crowd-sourced; an item may be a television series or a family name with the same label",
                           "'has part' inherited from a superclass ('building') applies to buildings in general, not to this house",
                           "every statement is existential or typical: 'a house has a door' never means every dwelling must have one (N7A.2R)"};
    return d;
  }

  std::vector<RawClaim> read(const std::vector<std::pair<std::string, Json>>& documents, std::vector<std::string>& problems) const override {
    std::vector<RawClaim> out;
    // 1. the items: id -> label / description, and which ids are physical things (not a series, a name, a genre)
    std::map<std::string, std::pair<std::string, std::string>> items;
    for (const auto& [file, doc] : documents) if (file.find("items") != std::string::npos && doc.contains("search") && doc.at("search").is_array())
      for (const auto& hit : doc.at("search")) items[hit.value("id", "")] = {hit.value("label", ""), hit.value("description", "")};
    if (items.empty()) problems.push_back("no wikidata-items document: subjects cannot be named; every claim is refused");
    // 2. the bindings
    for (const auto& [file, doc] : documents) {
      if (file.find("items") != std::string::npos) continue;
      const auto q0 = file.find("wikidata-Q"); if (q0 == std::string::npos) continue;
      const auto q1 = file.find('-', q0 + 9); const std::string qid = file.substr(q0 + 9, q1 == std::string::npos ? std::string::npos : q1 - (q0 + 9));
      const std::string tag = q1 == std::string::npos ? "" : file.substr(q1 + 1, file.rfind(".json") - (q1 + 1));
      auto it = items.find(qid);
      if (it == items.end()) { problems.push_back(file + ": item " + qid + " is not in the items document; refused"); continue; }
      const std::string subject = it->second.first, description = it->second.second;
      // a physical thing has a description a builder can use; a series, a name or a genre is left out and said
      static const char* notThings[] = {"television", "series", "family name", "surname", "music genre", "film", "album", "band", "species"};
      bool physical = true; for (const char* w : notThings) if (description.find(w) != std::string::npos) physical = false;
      if (!physical) { problems.push_back(file + ": item " + qid + " '" + subject + "' is " + description + "; not a physical thing; skipped"); continue; }
      if (!doc.contains("results") || !doc.at("results").contains("bindings")) { problems.push_back(file + ": not a SPARQL result"); continue; }
      // P279: the classes this thing is declared to be. A taxonomy statement, never a part.
      if (tag == "subclass") {
        for (const auto& b : doc.at("results").at("bindings")) {
          RawClaim c; c.source = "wikidata"; c.subject = subject; c.subject_id = qid; c.predicate = "is_a"; c.claim_class = ClaimClass::Taxonomy;
          c.object = b.contains("cLabel") ? b.at("cLabel").value("value", "") : "";
          const std::string uri = b.contains("c") ? b.at("c").value("value", "") : ""; c.object_id = uri.substr(uri.rfind('/') + 1);
          c.document_url = "https://www.wikidata.org/wiki/" + qid; c.payload = b; c.scope = "direct"; c.confidence = 0.9;
          if (c.object.empty() || c.object == c.object_id) { problems.push_back(file + ": class " + c.object_id + " has no English label; skipped"); continue; }
          out.push_back(c);
        }
        continue;
      }
      for (const auto& b : doc.at("results").at("bindings")) {
        RawClaim c; c.source = "wikidata"; c.subject = subject; c.subject_id = qid; c.predicate = "has_part"; c.claim_class = ClaimClass::CandidateComponent;
        c.object = b.contains("partLabel") ? b.at("partLabel").value("value", "") : "";
        const std::string uri = b.contains("part") ? b.at("part").value("value", "") : ""; c.object_id = uri.substr(uri.rfind('/') + 1);
        c.document_url = "https://www.wikidata.org/wiki/" + qid; c.payload = b;
        if (c.object.empty() || c.object == c.object_id) { problems.push_back(file + ": part " + c.object_id + " has no English label; skipped"); continue; }
        if (tag == "has-part") { c.scope = "direct"; c.confidence = 0.8; }
        else if (tag == "inherited-has-part") { const std::string cls = b.contains("classLabel") ? b.at("classLabel").value("value", "") : "a class"; c.scope = "inherited from class '" + cls + "'"; c.confidence = 0.55; c.known_limitations = {"stated of the class '" + cls + "', not of this thing"}; }
        else if (tag == "part-of") { c.scope = "reverse of part-of"; c.confidence = 0.7; }
        else { problems.push_back(file + ": unknown document kind '" + tag + "'; skipped"); continue; }
        out.push_back(c);
      }
    }
    return out;
  }

 private:
  std::string version_, hash_, retrieved_;
};

}  // namespace nexa::knowledge::adapters
