"""N7A.2: read-only qualification of candidate knowledge sources against the seven facts the frozen home needs.

This asks each candidate source, over its public read-only interface, whether it states the facts N7A.1 found missing.
It downloads no dataset, writes nothing into assets/ and builds no knowledge pack: deciding to ingest a source comes
after this matrix, not before. Every raw response is kept under builds/logs/source-study/<stamp>/.

The seven facts (from N7A.1):
  F1 a dwelling has exterior walls                    F5 a door or window is hosted by a wall
  F2 a dwelling has an entrance door                  F6 a staircase connects two storeys
  F3 a dwelling has windows                           F7 an upper floor's load reaches the foundation
  F4 a multi-storey dwelling has vertical circulation

    python tools/validation/source-qualification-probe.py [--out docs/results]

Sources probed here are only those with a public read-only interface and a stated licence. Sources that need a local
copy (WordNet) or whose licence forbids derivatives (IFC) are recorded in the matrix as desk-reviewed, not probed.
"""

import argparse, json, re, subprocess, sys, time, urllib.parse
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
UA = "NEXA-4 source qualification probe (read-only; no dataset download; owner review)"
FACTS = {
    "F1": "a dwelling has exterior walls", "F2": "a dwelling has an entrance door", "F3": "a dwelling has windows",
    "F4": "a multi-storey dwelling has vertical circulation", "F5": "a door or window is hosted by a wall",
    "F6": "a staircase connects two storeys", "F7": "an upper floor's load reaches the foundation",
}


def fetch(url, folder, name, timeout=40):
    started = time.time()
    try:
        r = subprocess.run(["curl.exe", "-sSL", "-m", str(timeout), "-w", "%{http_code}", "-H", "Accept: application/json, text/turtle;q=0.9, */*;q=0.5",
                            "-H", "User-Agent: " + UA, url], capture_output=True, timeout=timeout + 15)
        raw = r.stdout
        status = int(raw[-3:].decode("ascii", "ignore") or "0"); body = raw[:-3]
    except Exception as e:
        (folder / f"{name}.error.txt").write_text(f"{url}\n{e!r}\n", encoding="utf-8")
        return {"url": url, "ok": False, "error": repr(e), "seconds": round(time.time() - started, 1)}
    (folder / f"{name}.raw").write_bytes(body)
    if r.returncode != 0 or status >= 400:
        return {"url": url, "ok": False, "error": f"http {status}, curl exit {r.returncode}", "seconds": round(time.time() - started, 1), "bytes": len(body)}
    return {"url": url, "ok": True, "status": status, "bytes": len(body), "text": body.decode("utf-8", "ignore"), "seconds": round(time.time() - started, 1)}


def wordset(text):
    return set(re.findall(r"[a-z]+", (text or "").lower()))


def probe_wikidata(folder):
    out = {"source": "wikidata", "kind": "linked data, public SPARQL and API",
           "licence": "CC0 1.0", "licence_url": "https://www.wikidata.org/wiki/Wikidata:Licensing",
           "redistribution": "yes, public domain dedication", "offline_use": "yes (dumps published; not fetched here)",
           "versioning": "live database; a probe is dated, dumps are dated", "calls": [], "facts": {}, "notes": []}
    sparql = "https://query.wikidata.org/sparql?format=json&query="
    # F1-F4: the parts Wikidata states for a house (Q3947), direct P527 and reverse P361
    q_parts = 'SELECT ?p ?pLabel WHERE { { wd:Q3947 wdt:P527 ?p } UNION { ?p wdt:P361 wd:Q3947 } SERVICE wikibase:label { bd:serviceParam wikibase:language "en". } } LIMIT 100'
    r = fetch(sparql + urllib.parse.quote(q_parts), folder, "wikidata-house-parts"); out["calls"].append({k: v for k, v in r.items() if k != "text"})
    labels = []
    if r.get("ok"):
        try:
            for b in json.loads(r["text"])["results"]["bindings"]: labels.append(b.get("pLabel", {}).get("value", ""))
        except Exception as e: out["notes"].append(f"house parts unreadable: {e!r}")
    have = wordset(" ".join(labels))
    out["labels_house_parts"] = sorted(set(labels))
    out["facts"]["F1"] = {"stated": "wall" in have or "walls" in have, "evidence": "P527/P361 labels: " + ", ".join(sorted(set(labels))[:12])}
    out["facts"]["F2"] = {"stated": "door" in have, "evidence": "same list"}
    out["facts"]["F3"] = {"stated": "window" in have, "evidence": "same list"}
    out["facts"]["F4"] = {"stated": bool({"stair", "stairs", "staircase", "stairway", "lift", "elevator"} & have), "evidence": "same list"}
    time.sleep(1.0)
    # F6: does Wikidata connect a stair to storeys at all? its "connects with" (P2789) on stairs (Q12511)
    q_stair = 'SELECT ?p ?pLabel ?v ?vLabel WHERE { VALUES ?p { wdt:P2789 wdt:P361 wdt:P1552 } wd:Q12511 ?p ?v . SERVICE wikibase:label { bd:serviceParam wikibase:language "en". } } LIMIT 50'
    r2 = fetch(sparql + urllib.parse.quote(q_stair), folder, "wikidata-stairs"); out["calls"].append({k: v for k, v in r2.items() if k != "text"})
    stair_vals = []
    if r2.get("ok"):
        try:
            for b in json.loads(r2["text"])["results"]["bindings"]: stair_vals.append(b.get("vLabel", {}).get("value", ""))
        except Exception as e: out["notes"].append(f"stairs unreadable: {e!r}")
    out["stairs_statements"] = sorted(set(stair_vals))
    out["facts"]["F6"] = {"stated": bool({"storey", "floor", "level"} & wordset(" ".join(stair_vals))), "evidence": "Q12511 P2789/P361/P1552: " + (", ".join(sorted(set(stair_vals))[:10]) or "nothing")}
    time.sleep(1.0)
    # F5 and F7: is there any property in Wikidata that expresses hosting or a load path between building elements?
    q_prop = 'SELECT ?p ?pLabel WHERE { ?p wikibase:propertyType ?t . ?p rdfs:label ?pLabel . FILTER(LANG(?pLabel)="en") FILTER(CONTAINS(LCASE(?pLabel), "hosted") || CONTAINS(LCASE(?pLabel), "supports structure") || CONTAINS(LCASE(?pLabel), "load-bearing") || CONTAINS(LCASE(?pLabel), "opens into")) } LIMIT 30'
    r3 = fetch(sparql + urllib.parse.quote(q_prop), folder, "wikidata-structural-properties"); out["calls"].append({k: v for k, v in r3.items() if k != "text"})
    props = []
    if r3.get("ok"):
        try:
            for b in json.loads(r3["text"])["results"]["bindings"]: props.append(b.get("pLabel", {}).get("value", ""))
        except Exception as e: out["notes"].append(f"properties unreadable: {e!r}")
    out["structural_properties"] = sorted(set(props))
    out["facts"]["F5"] = {"stated": False, "evidence": "properties matching hosting/opening-into: " + (", ".join(props) or "none")}
    out["facts"]["F7"] = {"stated": False, "evidence": "properties matching load-bearing/supports-structure: " + (", ".join(props) or "none")}
    time.sleep(1.0)
    # F4's missing link: Wikidata says stairs are part of a building; is a house a building?
    q_sub = 'SELECT ?c ?cLabel WHERE { wd:Q3947 wdt:P279 ?c . SERVICE wikibase:label { bd:serviceParam wikibase:language "en". } } LIMIT 20'
    r5 = fetch(sparql + urllib.parse.quote(q_sub), folder, "wikidata-house-subclass"); out["calls"].append({k: v for k, v in r5.items() if k != "text"})
    classes = []
    if r5.get("ok"):
        try:
            for b in json.loads(r5["text"])["results"]["bindings"]: classes.append(b.get("cLabel", {}).get("value", ""))
        except Exception as e: out["notes"].append(f"subclass unreadable: {e!r}")
    out["house_subclass_of"] = sorted(set(classes))
    stairs_in_building = bool({"building"} & wordset(" ".join(stair_vals)))
    house_is_building = bool({"building", "dwelling", "structure"} & wordset(" ".join(classes)))
    out["facts"]["F4"] = {"stated": stairs_in_building and house_is_building,
                          "evidence": ("stairs P361 -> " + ", ".join(sorted(set(stair_vals))[:6]) + "; house P279 -> " + ", ".join(out["house_subclass_of"][:6])
                                       + (" : 'a staircase is part of a building' reaches a house through the subclass, though Wikidata never says a multi-storey dwelling NEEDS one" if stairs_in_building and house_is_building else ""))}
    time.sleep(1.0)
    # the alias question N7 ran into: does the entity search resolve "home" to the house item?
    r4 = fetch("https://www.wikidata.org/w/api.php?action=wbsearchentities&format=json&language=en&type=item&limit=5&search=home", folder, "wikidata-home-search")
    out["calls"].append({k: v for k, v in r4.items() if k != "text"})
    hits = []
    if r4.get("ok"):
        try: hits = [(h.get("id"), h.get("label"), h.get("description", "")) for h in json.loads(r4["text"]).get("search", [])]
        except Exception as e: out["notes"].append(f"home search unreadable: {e!r}")
    out["home_search"] = hits
    out["notes"].append("'home' resolves to: " + "; ".join(f"{i} {l} ({d})" for i, l, d in hits[:3]) + " - an alias to Q3947 (house) needs its own cited statement")
    return out


def probe_conceptnet(folder):
    out = {"source": "conceptnet", "kind": "commonsense graph, public API",
           "licence": "CC BY-SA 4.0 (data); some contributing sources carry their own terms", "licence_url": "https://github.com/commonsense/conceptnet5/wiki/Copying",
           "redistribution": "yes with attribution AND share-alike: a pack containing it must be licensed alike",
           "offline_use": "yes (dumps published; not fetched here)", "versioning": "5.7.0 (2019); API not versioned per call",
           "calls": [], "facts": {}, "notes": []}
    base = "https://api.conceptnet.io"
    queries = {"house-hasa": "/query?start=/c/en/house&rel=/r/HasA&limit=60",
               "house-partof": "/query?end=/c/en/house&rel=/r/PartOf&limit=60",
               "staircase-partof": "/query?start=/c/en/staircase&rel=/r/PartOf&limit=30",
               "staircase-usedfor": "/query?start=/c/en/staircase&rel=/r/UsedFor&limit=30",
               "door-partof": "/query?start=/c/en/door&rel=/r/PartOf&limit=30"}
    labels = {}
    for tag, path in queries.items():
        r = fetch(base + path, folder, "conceptnet-" + tag); out["calls"].append({k: v for k, v in r.items() if k != "text"})
        got = []
        if r.get("ok"):
            try:
                for e in json.loads(r["text"]).get("edges", []):
                    got.append((e.get("start", {}).get("label", ""), e.get("rel", {}).get("label", ""), e.get("end", {}).get("label", "")))
            except Exception as ex: out["notes"].append(f"{tag} unreadable: {ex!r}")
        labels[tag] = got
        time.sleep(1.0)
    house = wordset(" ".join(a + " " + b for a, _, b in labels.get("house-hasa", []) + labels.get("house-partof", [])))
    out["house_edges"] = labels.get("house-hasa", [])[:20]
    out["staircase_edges"] = labels.get("staircase-partof", []) + labels.get("staircase-usedfor", [])
    out["facts"]["F1"] = {"stated": "wall" in house or "walls" in house, "evidence": f"{len(labels.get('house-hasa', []))} HasA edges, {len(labels.get('house-partof', []))} PartOf edges"}
    out["facts"]["F2"] = {"stated": "door" in house, "evidence": "same edges"}
    out["facts"]["F3"] = {"stated": "window" in house, "evidence": "same edges"}
    stair = wordset(" ".join(a + " " + b for a, _, b in out["staircase_edges"]))
    out["facts"]["F4"] = {"stated": bool({"house", "building", "home"} & stair), "evidence": "staircase PartOf/UsedFor: " + (", ".join(f"{a} {r} {b}" for a, r, b in out["staircase_edges"][:6]) or "nothing")}
    out["facts"]["F5"] = {"stated": False, "evidence": "ConceptNet has no relation expressing an opening hosted by an element"}
    out["facts"]["F6"] = {"stated": bool({"floor", "floors", "storey", "level"} & stair), "evidence": "same staircase edges"}
    out["facts"]["F7"] = {"stated": False, "evidence": "ConceptNet has no relation expressing a load path"}
    return out


def probe_bot(folder):
    """Building Topology Ontology (W3C Linked Building Data CG): a schema of building topology relations."""
    out = {"source": "bot (Building Topology Ontology, W3C LBD CG)", "kind": "OWL ontology (schema-level relations)",
           "licence": "(read from the document)", "licence_url": "https://w3id.org/bot#", "redistribution": "(read from the document)",
           "offline_use": "one small TTL document", "versioning": "version IRI in the document", "calls": [], "facts": {}, "notes": []}
    r = fetch("https://raw.githubusercontent.com/w3c-lbd-cg/bot/gh-pages/bot.ttl", folder, "bot-ontology")
    out["calls"].append({k: v for k, v in r.items() if k != "text"})
    text = r.get("text", "")
    if not r.get("ok"):
        out["notes"].append("not reachable read-only; matrix row stays desk-review only")
        return out
    terms = {t: (t in text) for t in ["hasStorey", "hasBuilding", "hostsElement", "adjacentElement", "containsElement", "interfaceOf", "hasSubElement", "Storey", "Element", "Building", "Zone"]}
    out["vocabulary_present"] = terms
    lic = re.findall(r"(?:license|licence|rights)[^\n]{0,200}", text, flags=re.I)[:5]
    ver = re.findall(r"versionInfo[^\n]{0,120}", text)[:3] + re.findall(r"owl:versionIRI[^\n]{0,120}", text)[:3]
    out["licence"] = "; ".join(lic) or "no licence line found in the document"
    out["versioning"] = "; ".join(ver) or "no version line found"
    # BOT is a schema: it supplies the RELATION VOCABULARY, and states no fact about a dwelling. Only F5 is a relation
    # it actually defines; the rest are facts a schema cannot state.
    out["facts"]["F1"] = {"stated": False, "evidence": "bot:Element and bot:containsElement are vocabulary; the ontology never states that a dwelling has walls"}
    out["facts"]["F2"] = {"stated": False, "evidence": "no statement that a dwelling has a door"}
    out["facts"]["F3"] = {"stated": False, "evidence": "no statement that a dwelling has windows"}
    out["facts"]["F4"] = {"stated": False, "evidence": "no statement that a multi-storey dwelling needs circulation"}
    out["facts"]["F5"] = {"stated": bool(terms["hostsElement"]), "evidence": "bot:hostsElement defines exactly 'an element hosts another element' (a wall hosts a window): the hosting RELATION, under a permissive licence"}
    out["facts"]["F6"] = {"stated": False, "evidence": "bot:hasStorey orders storeys, but bot defines no circulation relation between them"}
    out["facts"]["F7"] = {"stated": False, "evidence": "bot models topology, not load paths"}
    return out


def probe_taginfo(folder):
    out = {"source": "openstreetmap (taginfo)", "kind": "map data tag statistics", "licence": "ODbL 1.0 (data)",
           "licence_url": "https://www.openstreetmap.org/copyright", "redistribution": "yes with attribution AND share-alike (ODbL)",
           "offline_use": "yes (planet dumps; not fetched here)", "versioning": "live; taginfo snapshots dated", "calls": [], "facts": {}, "notes": []}
    r = fetch("https://taginfo.openstreetmap.org/api/4/key/stats?key=building:levels", folder, "taginfo-building-levels")
    out["calls"].append({k: v for k, v in r.items() if k != "text"})
    count = None
    if r.get("ok"):
        try: count = json.loads(r["text"])["data"][0]["count"]
        except Exception: pass
    out["notes"].append(f"building:levels used {count} times" if count else "count unavailable")
    for f in FACTS: out["facts"][f] = {"stated": False, "evidence": "map tags describe instances of real buildings, not what a dwelling must have; no hosting, circulation or load-path tag"}
    return out


def probe_wikipedia(folder):
    """Encyclopaedic text (CC BY-SA 4.0): the only freely licensed place that states the circulation and load-path facts."""
    out = {"source": "wikipedia (REST summary)", "kind": "encyclopaedic prose",
           "licence": "CC BY-SA 4.0", "licence_url": "https://en.wikipedia.org/wiki/Wikipedia:Copyrights",
           "redistribution": "yes with attribution AND share-alike: a pack quoting it must be licensed alike",
           "offline_use": "yes (dumps published; not fetched here)", "versioning": "per-revision id, returned with each summary",
           "calls": [], "facts": {}, "notes": []}
    pages = {"Stairs": "F6", "Load_path": "F7", "Storey": "F4"}
    text_of = {}
    for page, fact in pages.items():
        r = fetch("https://en.wikipedia.org/api/rest_v1/page/summary/" + page, folder, "wikipedia-" + page.lower())
        out["calls"].append({k: v for k, v in r.items() if k != "text"})
        extract, rev = "", ""
        if r.get("ok"):
            try:
                doc = json.loads(r["text"]); extract = doc.get("extract", ""); rev = str(doc.get("revision", ""))
            except Exception as e: out["notes"].append(f"{page} unreadable: {e!r}")
        text_of[fact] = (extract, rev, page)
        time.sleep(1.0)
    def says(fact, words_any):
        extract, rev, page = text_of.get(fact, ("", "", ""))
        low = extract.lower()
        hit = any(w in low for w in words_any)
        return {"stated": hit, "evidence": (f"{page} (rev {rev}): \"" + extract[:170].replace(chr(10), " ") + "\"") if extract else f"{page}: not retrieved"}
    out["facts"]["F1"] = {"stated": False, "evidence": "not probed for parts; Wikidata covers those under CC0"}
    out["facts"]["F2"] = {"stated": False, "evidence": "same"}
    out["facts"]["F3"] = {"stated": False, "evidence": "same"}
    out["facts"]["F4"] = says("F4", ["floor", "level", "storey"])
    out["facts"]["F5"] = {"stated": False, "evidence": "not probed; BOT defines the hosting relation under a permissive licence"}
    out["facts"]["F6"] = says("F6", ["floor", "level", "storey", "connect"])
    out["facts"]["F7"] = says("F7", ["load", "foundation", "ground", "structure"])
    return out


DESK_REVIEW = [
    {"source": "WordNet 3.1 (Princeton)", "kind": "lexical database, meronymy", "licence": "WordNet 3.0 licence (permissive, BSD-like; free redistribution with the notice)",
     "licence_url": "https://wordnet.princeton.edu/license-and-commercial-use", "redistribution": "yes", "offline_use": "yes (a local copy is required; none is on this machine)",
     "versioning": "3.0 / 3.1, dated releases", "probed": False, "why_not_probed": "no public JSON API; the web interface is HTML and a local copy would be a download, which this study may not do",
     "facts": {"F1": "part meronyms of building/house are expected (wall, roof, door, window) - unverified without a local copy",
               "F2": "same", "F3": "same", "F4": "likely absent", "F5": "absent: meronymy has no hosting relation",
               "F6": "absent", "F7": "absent"}},
    {"source": "IFC 4.3 (buildingSMART / ISO 16739-1)", "kind": "industry data schema", "licence": "specification text CC BY-ND 4.0",
     "licence_url": "https://technical.buildingsmart.org/standards/ifc/", "redistribution": "NO derivatives of the document: a pack transformed from the specification text cannot be redistributed",
     "offline_use": "the document may be read, not re-published", "versioning": "IFC4.3 ADD2 (ISO 16739-1:2024)", "probed": False,
     "why_not_probed": "licence forbids derivatives, so it is disqualified as a pack source before any probe; it stays a citation for evaluation truth",
     "facts": {"F1": "states IfcWall as a building element", "F2": "IfcDoor", "F3": "IfcWindow", "F4": "IfcStair 'allows occupants to walk from one floor level to another'",
               "F5": "IfcRelVoidsElement + IfcRelFillsElement: exactly the hosting relation", "F6": "IfcStair between storeys", "F7": "IfcRelConnectsElements, load-bearing flags"}},
    {"source": "Brick Schema", "kind": "building metadata ontology", "licence": "BSD 3-clause", "licence_url": "https://github.com/BrickSchema/Brick/blob/master/LICENSE",
     "redistribution": "yes", "offline_use": "yes (small TTL)", "versioning": "1.3, dated releases", "probed": False,
     "why_not_probed": "its scope is spaces, equipment and points (HVAC, sensors); it has Floor and Room but no door, window, wall, stair or load path - it cannot supply the missing facts",
     "facts": {"F1": "no", "F2": "no", "F3": "no", "F4": "no", "F5": "no", "F6": "no", "F7": "no"}},
]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", default=str(ROOT / "docs" / "results"))
    a = ap.parse_args()
    stamp = time.strftime("%Y%m%d-%H%M%S")
    folder = ROOT / "builds" / "logs" / "source-study" / stamp
    folder.mkdir(parents=True, exist_ok=True)
    sources = [probe_wikidata(folder), probe_conceptnet(folder), probe_bot(folder), probe_wikipedia(folder), probe_taginfo(folder)]
    report = {"schema": "nexa.source-qualification.v1", "written_utc": time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime()),
              "read_only": True, "downloaded_dataset": False, "raw_responses": str(folder.relative_to(ROOT)),
              "facts": FACTS, "probed": sources, "desk_reviewed": DESK_REVIEW}
    out = Path(a.out) / f"SOURCE-QUALIFICATION-{stamp}.json"
    out.write_text(json.dumps(report, indent=1), encoding="utf-8")
    print(f"raw responses: {folder}\n")
    for s in sources:
        ok = sum(1 for c in s["calls"] if c.get("ok"))
        print(f"{s['source']}  ({s['licence'][:60]})  calls ok {ok}/{len(s['calls'])}")
        for f in sorted(s["facts"]):
            v = s["facts"][f]
            print(f"   {f} {'YES' if v['stated'] else 'no '}  {FACTS[f][:46]:<48} {v['evidence'][:90]}")
        for n in s.get("notes", []): print("   note: " + n[:150])
        print()
    print(f"report -> {out}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
