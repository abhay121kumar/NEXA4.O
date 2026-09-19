# Building Topology Ontology (BOT) 0.3.2 — attribution

`bot.ttl` in this folder is a verbatim copy of the Building Topology Ontology as retrieved on **2026-09-13** by the
read-only source study (`tools/validation/source-qualification-probe.py`). It is not modified in any way.

| | |
|---|---|
| Title | The Building Topology Ontology (BOT) |
| Version | `owl:versionInfo "0.3.2"`, `owl:versionIRI <https://w3id.org/bot-0.3.2>`, modified 2020-07-31 |
| Namespace | `https://w3id.org/bot#` |
| Licence | **Creative Commons Attribution 1.0** — `dcterms:license <https://creativecommons.org/licenses/by/1.0/>` |
| Creators | Mads Holten Rasmussen, Pieter Pauwels, Maxime Lefrançois, Georg Ferdinand Schneider |
| Contributor | All contributing members of the W3C Linked Building Data Community Group |
| SHA-256 of this copy | `0f51c7f192d5e694a9c465cbc883448c64790ffabc3c1e8d6530912c45510d73` |

The licence requires attribution and permits redistribution and derivative works. Any NEXA knowledge pack built from
this file carries the same attribution in its source descriptor, and every claim derived from it carries the licence
string read out of the file itself.

**What NEXA uses it for, and what it does not.** BOT is a vocabulary: it defines what relations such as
`bot:hasSubElement` and `bot:hasStorey` mean. It states no fact about any kind of thing — it does not say that a
dwelling has walls, and it does not say that a window is hosted by a wall. Claims built from it are
`predicate_definition` class and can neither propose a part nor fail an answer. See
`docs/baseline/SOURCE-QUALIFICATION-MATRIX-v2.md`.

Two details are recorded because they were got wrong once: `bot:hostsElement` is `owl:deprecated true` in this version
and is not ingested, and `bot:hasSubElement` is documented as covering **either** hosting **or** subcomposition, so it
is not a synonym for NEXA's `opens_through`.
