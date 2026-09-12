"""WP3 coverage probe: can a candidate licensed knowledge source supply what the home acceptance needs?

Read-only. It asks public APIs a handful of questions about one subject, keeps every raw response under
builds/logs/knowledge-probe/<stamp>/, and scores coverage against the acceptance requirements. It downloads no dataset
and writes nothing into assets/. Whether to fetch and incorporate a source is the owner's decision, made on these
numbers and on the licence, never on popularity.

    python tools/validation/knowledge-coverage-probe.py [--subject house] [--out docs/results]

Sources probed online:
  wikidata    SPARQL over the public endpoint (CC0). "has part(s)" (P527) and the reverse "part of" (P361).
  conceptnet  api.conceptnet.io (data CC BY-SA 4.0 - attribution and share-alike apply). HasA, PartOf, AtLocation, MadeOf.
Not probed online: WordNet (needs a local copy; its web form is HTML), IFC (a specification, CC BY-ND, not a data API).

What the home acceptance needs from a source (the probe's requirement list):
  parts       storey/floor/level, wall, roof, door, window, staircase/stairs, foundation
  relations   floor ordering (above/below), a structural support path, an opening hosted by a wall,
              a staircase connecting levels
  provenance  every claim carries the source, the entity id and the licence
"""

import argparse, json, re, subprocess, sys, time, urllib.parse
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
REQUIRED_PARTS = {
    "storey": ["storey", "story", "floor", "level"], "wall": ["wall"], "roof": ["roof"], "door": ["door"],
    "window": ["window"], "staircase": ["staircase", "stairs", "stair", "stairway"], "foundation": ["foundation", "footing"],
}
REQUIRED_RELATIONS = ["floor ordering (above/below)", "structural support path", "opening hosted by a wall", "staircase connects levels"]
UA = {"User-Agent": "NEXA-4 knowledge coverage probe (read-only; owner review)", "Accept": "application/json"}


def fetch(url, folder, name, timeout=30):
    """One GET through the system curl (Windows certificate store; Python's bundled roots were stale for 2026-09), raw body kept."""
    started = time.time()
    try:
        r = subprocess.run(["curl.exe", "-sS", "-m", str(timeout), "-w", "%{http_code}", "-H", "Accept: application/json",
                            "-H", "User-Agent: " + UA["User-Agent"], url], capture_output=True, timeout=timeout + 10)
        raw = r.stdout
        status = int(raw[-3:].decode("ascii", "ignore") or "0"); body = raw[:-3]
        if r.returncode != 0 or status >= 400:
            (folder / f"{name}.error.txt").write_text(f"{url}\ncurl exit {r.returncode} http {status}\n{r.stderr.decode('utf-8', 'ignore')}\n{body[:400].decode('utf-8', 'ignore')}\n", encoding="utf-8")
            return {"url": url, "ok": False, "error": f"http {status}, curl exit {r.returncode}", "seconds": round(time.time() - started, 1)}
    except Exception as e:  # network refused, offline, rate limited: recorded, never hidden
        (folder / f"{name}.error.txt").write_text(f"{url}\n{e!r}\n", encoding="utf-8")
        return {"url": url, "ok": False, "error": repr(e), "seconds": round(time.time() - started, 1)}
    (folder / f"{name}.json").write_bytes(body)
    try:
        data = json.loads(body.decode("utf-8"))
    except Exception as e:
        return {"url": url, "ok": False, "error": f"not JSON: {e!r}", "status": status, "seconds": round(time.time() - started, 1)}
    return {"url": url, "ok": True, "status": status, "data": data, "seconds": round(time.time() - started, 1)}


def words(text):
    return re.findall(r"[a-z]+", (text or "").lower())


def covered(labels):
    """Which required parts the labels answer to (any word of any alias, singular/plural tolerant)."""
    have = set()
    for l in labels:
        for w in words(l):
            have.add(w); have.add(w[:-1] if w.endswith("s") else w + "s")
    return {k: any(a in have for a in aliases) for k, aliases in REQUIRED_PARTS.items()}


def probe_wikidata(subject, folder):
    endpoint = "https://query.wikidata.org/sparql?format=json&query="
    # the subject's item(s) by English label, then its parts and what lists it as their whole
    q_item = f'SELECT ?item ?itemLabel WHERE {{ ?item rdfs:label "{subject}"@en . ?item wdt:P31 wd:Q16889133 . }} LIMIT 5'
    q_item_any = f'SELECT ?item ?itemLabel ?desc WHERE {{ ?item rdfs:label "{subject}"@en . OPTIONAL {{ ?item schema:description ?desc FILTER(LANG(?desc)="en") }} }} LIMIT 10'
    out = {"source": "wikidata", "licence": "CC0 1.0 (https://www.wikidata.org/wiki/Wikidata:Licensing)", "calls": []}
    # the ranked entity search puts the common noun first ("house": Q3947); a plain label match returned a children's game
    search = f"https://www.wikidata.org/w/api.php?action=wbsearchentities&format=json&language=en&type=item&limit=5&search={urllib.parse.quote(subject)}"
    r = fetch(search, folder, "wikidata-items"); out["calls"].append({k: v for k, v in r.items() if k != "data"})
    items = []
    if r.get("ok"):
        for hit in r["data"].get("search", []):
            items.append({"id": hit.get("id", ""), "label": hit.get("label", ""), "description": hit.get("description", "")})
    out["items"] = items
    labels, claims = [], []
    for it in items[:3]:
        qid = it["id"]
        # direct parts, parts inherited from the class's superclasses (a house is a building; a building has walls), and what calls itself part of it
        q_parts = f'SELECT ?part ?partLabel WHERE {{ wd:{qid} wdt:P527 ?part . SERVICE wikibase:label {{ bd:serviceParam wikibase:language "en". }} }} LIMIT 100'
        q_inherited = f'SELECT DISTINCT ?part ?partLabel ?class ?classLabel WHERE {{ wd:{qid} wdt:P279+ ?class . ?class wdt:P527 ?part . SERVICE wikibase:label {{ bd:serviceParam wikibase:language "en". }} }} LIMIT 200'
        q_whole = f'SELECT ?part ?partLabel WHERE {{ ?part wdt:P361 wd:{qid} . SERVICE wikibase:label {{ bd:serviceParam wikibase:language "en". }} }} LIMIT 100'
        for tag, q, rel in (("has-part", q_parts, "has_part"), ("inherited-has-part", q_inherited, "has_part"), ("part-of", q_whole, "has_part")):
            rr = fetch(endpoint + urllib.parse.quote(q), folder, f"wikidata-{qid}-{tag}"); out["calls"].append({k: v for k, v in rr.items() if k != "data"})
            if rr.get("ok"):
                for b in rr["data"].get("results", {}).get("bindings", []):
                    label = b.get("partLabel", {}).get("value", "")
                    labels.append(label)
                    claims.append({"whole": qid, "relation": rel, "part": b["part"]["value"].rsplit("/", 1)[-1], "part_label": label, "provenance": f"wikidata:{qid}/{tag}"})
            time.sleep(1.0)   # the public endpoint asks for restraint
    out["claims"] = claims
    out["part_coverage"] = covered(labels)
    out["relation_coverage"] = {r: False for r in REQUIRED_RELATIONS}   # Wikidata's part-of carries no ordering, support or hosting
    out["labels"] = sorted(set(labels))
    return out


def probe_conceptnet(subject, folder):
    base = "https://api.conceptnet.io"
    out = {"source": "conceptnet", "licence": "CC BY-SA 4.0 (https://github.com/commonsense/conceptnet5/blob/master/LICENSE.txt)", "calls": [], "claims": []}
    labels = []
    queries = [("HasA", f"/query?start=/c/en/{subject}&rel=/r/HasA&limit=100"), ("PartOf", f"/query?end=/c/en/{subject}&rel=/r/PartOf&limit=100"),
               ("AtLocation", f"/query?end=/c/en/{subject}&rel=/r/AtLocation&limit=100"), ("MadeOf", f"/query?start=/c/en/{subject}&rel=/r/MadeOf&limit=50")]
    for tag, path in queries:
        r = fetch(base + path, folder, f"conceptnet-{tag}"); out["calls"].append({k: v for k, v in r.items() if k != "data"})
        if r.get("ok"):
            for e in r["data"].get("edges", []):
                start = e.get("start", {}).get("label", ""); end = e.get("end", {}).get("label", "")
                other = end if tag in ("HasA", "MadeOf") else start
                labels.append(other)
                out["claims"].append({"relation": tag, "start": start, "end": end, "weight": e.get("weight"), "surface": e.get("surfaceText"),
                                      "provenance": "conceptnet:" + e.get("@id", ""), "sources": [s.get("contributor", "") for s in e.get("sources", [])][:3]})
        time.sleep(1.0)
    out["part_coverage"] = covered(labels)
    out["relation_coverage"] = {r: False for r in REQUIRED_RELATIONS}   # commonsense edges do not order floors or carry loads
    out["labels"] = sorted(set(labels))
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--subject", default="house")
    ap.add_argument("--out", default=str(ROOT / "docs" / "results"))
    args = ap.parse_args()
    stamp = time.strftime("%Y%m%d-%H%M%S")
    folder = ROOT / "builds" / "logs" / "knowledge-probe" / stamp
    folder.mkdir(parents=True, exist_ok=True)
    report = {"schema": "nexa.knowledge-coverage-probe.v1", "written_utc": time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime()), "subject": args.subject,
              "read_only": True, "downloaded": False, "raw_responses": str(folder.relative_to(ROOT)),
              "requirements": {"parts": list(REQUIRED_PARTS), "relations": REQUIRED_RELATIONS},
              "sources": [probe_wikidata(args.subject, folder), probe_conceptnet(args.subject, folder)],
              "not_probed": {"wordnet": "needs a local copy; the web interface is HTML, not an API",
                             "ifc": "a specification (CC BY-ND 4.0), not a data source; review before any transformation"}}
    for s in report["sources"]:
        s["parts_covered"] = sum(1 for v in s["part_coverage"].values() if v)
        s["parts_required"] = len(REQUIRED_PARTS)
    out = Path(args.out) / f"KNOWLEDGE-COVERAGE-PROBE-{stamp}.json"
    out.write_text(json.dumps(report, indent=1), encoding="utf-8")
    print(f"subject: {args.subject}   raw responses: {folder}")
    for s in report["sources"]:
        calls_ok = sum(1 for c in s["calls"] if c.get("ok")); print(f"\n{s['source']}  ({s['licence']})  calls ok {calls_ok}/{len(s['calls'])}  claims {len(s['claims'])}")
        print("  parts:     " + ", ".join(f"{k}={'yes' if v else 'no'}" for k, v in s["part_coverage"].items()) + f"   -> {s['parts_covered']}/{s['parts_required']}")
        print("  relations: " + ", ".join(f"{k}={'yes' if v else 'no'}" for k, v in s["relation_coverage"].items()))
        print("  labels:    " + ", ".join(s["labels"][:25]) + (" ..." if len(s["labels"]) > 25 else ""))
    print(f"\nreport -> {out}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
