# NEXA knowledge from documents, step 6: what NEXA's model read, as a knowledge pack under NEXA's own claim contract
# (nexa.knowledge-pack.v1, backend/libs/knowledge/claims.hpp) - one mechanism for all knowledge, validated by the same
# loader as every other pack (plan NEXA-UNDERSTAND-ASSUME-BUILD-EXPLAIN-PLAN-2026-10-22, M1).
#
# Each checked statement becomes one claim, whatever the part:
#   what it is / what it is for -> predicate "function"            (part_a = the part, object = the words)
#   needs                       -> predicate "requires"            (object = the part needed; value.kind = its kind)
#   relations / placement       -> predicate "relation:<relation>" (object = the other part or space; value: bound, clearance)
#   sizes                       -> predicate "has_dimension"       (value: measure, si, unit, bound, when, of)
# A regulation's sizes and placement are normative requirements whose basis names the document and page; everything
# else is a candidate (what the documents say is typical). Statements nobody has marked carry confidence 0.6, so by the
# store's own rule (>= 0.75) they can never fail an answer: they are used as assumptions NEXA states and the person can
# change. Marked right: 0.9. Marked wrong: left out. Each claim's source_url opens the PDF at its page.
# Building the pack is mechanical; shipping it (copying it into backend/assets/knowledge) is the owner's decision, as for
# every pack. Writes builds/knowledge/packs/requirements-from-documents-v1.json. Usage: python build_pack.py
#
# 2026-10-22, after the first full reading: which statement may size what NEXA builds is decided by checks.verdict (one
# sentence of a regulation holds the part, the measure or other thing, and the number; the case the rule is for is one
# NEXA can test, written as the claim's applicability). Only those become normative requirements; the rest are
# candidates, shown and never built from, with the reason in known_limitations. No alias claims are written (see below).
import json
import re
import sys
from datetime import datetime, timezone
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import checks  # noqa: E402  (this folder's own module)
import document_records  # noqa: E402  (this folder's own module: what was obtained, from resources/sources.json)

ROOT = Path(__file__).resolve().parents[3]
PASSAGES = ROOT / "builds" / "knowledge" / "document-text" / "passages.jsonl"
READ = ROOT / "builds" / "knowledge" / "requirements"
MARKS = ROOT / "machine-learning" / "knowledge" / "review" / "requirements-marks-v1.json"
MANIFEST = ROOT / "machine-learning" / "knowledge" / "sources-manifest.json"
OUT = ROOT / "builds" / "knowledge" / "packs" / "requirements-from-documents-v1.json"
OGL = "https://www.nationalarchives.gov.uk/doc/open-government-licence/version/3/"
LICENCE = {"uk": OGL, "vitruvius": "public domain (Project Gutenberg eBook #20239)", "downing": "public domain (1851 edition, Internet Archive scan)",
           "in-mbbl": "not stated by the publisher (Government of India, MoHUA); read on this machine only"}
SCALE = {"mm": 0.001, "m": 1.0, "mm2": 1e-6, "m2": 1.0}


def licence_of(sid):
    return LICENCE["uk"] if sid.startswith("uk-") else LICENCE.get(sid, "not stated")


def slug(s):
    return re.sub(r"[^a-z0-9]+", "-", (s or "").lower()).strip("-") or "x"


def main():
    manifest = {s["id"]: s for s in json.loads(MANIFEST.read_text(encoding="utf-8"))["sources"]}
    fetched = document_records.fetched_documents(ROOT)
    marks = json.loads(MARKS.read_text(encoding="utf-8"))["marks"] if MARKS.exists() else {}
    title_to_id = {s["title"]: sid for sid, s in manifest.items()}
    passages = {}
    for line in PASSAGES.read_text(encoding="utf-8").splitlines():
        p = json.loads(line)
        passages[p["id"]] = p["text"]
    sources, claims, seen = {}, [], set()
    for f in sorted(READ.glob("*.json")):
        r = json.loads(f.read_text(encoding="utf-8"))
        if "part" not in r:
            continue
        part = r["part"].strip().lower()
        terms = [r["part"]] + list(r.get("terms", []))
        for step in r.get("steps", []):
            for n, s in enumerate(step.get("statements", []), 1):
                if s["check"].startswith("SET ASIDE"):
                    continue
                sid_statement = f"{r['part']}/{step['step']}/{n}"
                mark = marks.get(sid_statement)
                src = title_to_id[s["source"]]
                regulation = manifest[src].get("jurisdiction", "none") != "none"
                verdict = checks.verdict(s, terms, passages.get(s["passage"], ""), regulation, mark)
                if verdict["use"] == "left out":
                    continue
                if src not in sources:
                    got = fetched[src]
                    sources[src] = {"name": src, "licence": licence_of(src), "url": manifest[src]["url"], "version": manifest[src]["title"],
                                    "hash": "sha256:" + got["sha256"], "retrieved_utc": got["fetched_utc"],
                                    "capabilities": ["functional", "spatial", "structural", "dimensional"] if regulation else ["functional", "spatial"],
                                    "known_limitations": [f"{manifest[src]['publisher']}; jurisdiction: {manifest[src]['jurisdiction']}",
                                                          "read by NEXA's local model; each claim checked only that its passage names the part and holds its number"]}
                k = s["kind"]
                claim = {"subject": part, "subject_id": "", "part_a": part, "scope": slug(manifest[src]["jurisdiction"]), "applicability": [], "negated": False,
                         "source": src, "source_url": f"{manifest[src]['url']}#page={s['page']}", "source_version": manifest[src]["title"],
                         "source_hash": "sha256:" + fetched[src]["sha256"], "licence": licence_of(src), "retrieved_utc": fetched[src]["fetched_utc"],
                         "confidence": 0.9 if mark == "right" else 0.6, "source_capabilities": sources[src]["capabilities"],
                         "known_limitations": [f"page {s['page']}, passage {s['passage']}: \"{' '.join(s['quote'].split())[:240]}\"",
                                               "marked right by the owner" if mark == "right" else "read by NEXA's local model and checked against its passage; not reviewed by the owner"],
                         "claim_class": "candidate_component", "basis": "", "value": None}
                if k in ("what it is", "what it is for"):
                    claim.update(predicate="function", object=s["statement"][:200])
                elif k == "needs":
                    claim.update(predicate="requires", object=s["part"].strip().lower(), value={"kind": s.get("part_kind", "other"), "why": s["statement"][:200]})
                elif k in ("relation", "placement"):
                    v = s.get("value") or 0
                    claim.update(predicate=f"relation:{slug(s['relation']).replace('-', '_')}", object=(s.get("to") or "").strip().lower() or "unspecified",
                                 value={"bound": verdict["bound"] or s.get("bound", ""), "value": v, "unit": s.get("unit", "none"),
                                        "si": v * SCALE[s["unit"]] if s.get("unit") in SCALE else v, "rule": s.get("rule", s["statement"])[:200]})
                elif k == "size":
                    v = s["value"]
                    claim.update(predicate="has_dimension", object=s.get("measure", "other"),
                                 value={"measure": s.get("measure", "other"), "si": v * SCALE[s["unit"]] if s["unit"] in SCALE else v,
                                        "unit": "m" if s["unit"] in ("mm", "m") else "m2" if s["unit"] in ("mm2", "m2") else s["unit"],
                                        "bound": verdict["bound"] or s["bound"], "bound_as_read": s["bound"], "when": s.get("when", ""), "of": s.get("of", "")})
                else:
                    continue
                if verdict["use"] == "build" and regulation and k in ("size", "placement"):
                    claim["claim_class"] = "normative_requirement"
                    claim["basis"] = f"{manifest[src]['title']}, page {s['page']}"
                    claim["applicability"] = verdict["conditions"]
                claim["known_limitations"].append(("used when NEXA builds: " if verdict["use"] == "build" else "shown, not built from: ") + verdict["why"])
                claim["claim_id"] = f"{src}/{slug(part)}/{slug(claim['predicate'])}/{slug(str(claim['object']))[:60]}/p{s['page']}-{n}"
                if claim["claim_id"] in seen:
                    continue
                seen.add(claim["claim_id"])
                claims.append(claim)
        # No alias claims: the other names the reading searched with are the model's, not a source's, and a pack alias
        # needs its own cited source (N4 record, section 8). A part named differently is read for itself (plan M1).
    OUT.parent.mkdir(parents=True, exist_ok=True)
    pack = {"schema": "nexa.knowledge-pack.v1", "pack_id": "requirements-from-documents", "version": "1",
            "built_utc": datetime.now(timezone.utc).isoformat(timespec="seconds"),
            "built_from": ["machine-learning/knowledge/sources-manifest.json", "builds/knowledge/requirements/*.json (read_requirements.py)"],
            "sources": list(sources.values()), "subjects": [], "claims": claims}
    OUT.write_text(json.dumps(pack, indent=1, ensure_ascii=False), encoding="utf-8")
    by = {}
    for c in claims:
        by[c["predicate"].split(":")[0]] = by.get(c["predicate"].split(":")[0], 0) + 1
    print(f"{len(claims)} claims from {len(sources)} sources ({by}); normative: {sum(1 for c in claims if c['claim_class'] == 'normative_requirement')} -> {OUT}")


if __name__ == "__main__":
    main()
