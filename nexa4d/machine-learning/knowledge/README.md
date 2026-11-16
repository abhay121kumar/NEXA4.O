# machine-learning/knowledge: what the documents say, read by NEXA's own model

The owner asked on 2026-10-22 for NEXA to learn from building documents. NEXA should know what each part of a thing is
for, what it needs, its sizes and where it goes. This folder turns legally free documents into checked statements and a
knowledge pack. The product reads that pack.

Plan: `docs/roadmap/NEXA-UNDERSTAND-ASSUME-BUILD-EXPLAIN-PLAN-2026-10-22.md` (M1).
Record: `docs/baseline/NEXA-ASSUME-BUILD-EXPLAIN-RECORD-2026-10-22.md`.

## The steps

Every step is generic. No part is named in the code; the parts come from the understanding.

| step | tool | what it writes |
|---|---|---|
| 1. fetch | `tools/fetch_sources.py` | the documents in `sources-manifest.json`, each into its own folder under `resources/documents/` (`building-rules/england/`, `building-rules/india/`, `books/`), each recorded with its hash by the resources tool in `resources/sources.json` (`devops/tools/resources-tool.ps1`) |
| 2. extract | `tools/extract_text.py` | each document's text by page (`builds/knowledge/document-text/`) |
| 3. passages | `tools/build_passages.py` | passages of about 900 characters and a TF-IDF index (the same folder) |
| 4. read | `tools/read_requirements.py --understanding <file>` | for every part, what the passages say, from NEXA's local model in closed JSON forms: what it is, what it is for, what it needs, its relations, its sizes, its placement (`builds/knowledge/requirements/<part>.json`) |
| 5. review | `tools/review_page.py write` / `read` | `review/requirements-review-v1.md`: every statement with NEXA's own verdict, for the owner to mark right or wrong (optional) |
| 6. pack | `tools/build_pack.py` | `builds/knowledge/packs/requirements-from-documents-v1.json`: a `nexa.knowledge-pack.v1` pack, loaded by NEXA's own claim store |

## What may size what NEXA builds

`tools/checks.py` decides. A statement drives the build only when all of these hold:

- one sentence of a regulation holds the part, the measure and the number (not one passage);
- the size is of the part itself, not of a piece of it (a step, a pane, a tread);
- the case the rule is for is one NEXA can test: the thing's height or its number of storeys.

A case NEXA cannot test is never used. Examples: a building's use, an "if" or "where" clause, a rule "for toilets
designed for wheelchairs".

Such statements become normative claims, with the document and page as their basis and the case as their
applicability. Everything else is a candidate: shown to the person, never built from. The owner's mark overrides NEXA's
verdict. **Wrong** leaves a statement out; **right** lets a regulation's statement be used.

The product side is `backend/libs/application/include/nexa/application/sourced_sizes.hpp`. It holds what stands
against these rules after every plan.

## Sources and licences

The sources are listed in `sources-manifest.json`:

- UK Approved Documents (Open Government Licence v3.0);
- the Indian Model Building Bye-Laws 2016;
- Vitruvius (Project Gutenberg);
- Downing (Internet Archive).

Books under copyright are not fetched. Reading takes 3 to 8 minutes per part with the 7B model on this CPU, and a part
is read once.
