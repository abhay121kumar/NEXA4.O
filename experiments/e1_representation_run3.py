"""E1 run 3: corrected real-source breadth and complete provenance envelope."""

from dataclasses import dataclass, fields, FrozenInstanceError
import hashlib
import html
import io
import json
import os
import re
import sys


ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FIXTURE = os.path.join(ROOT, "docs", "experiments", "P1-V2-FIXTURES.json")
P1_BASE = os.path.join(ROOT, "evidence", "stage-4", "p1-v2")
OUT = []


def emit(line=""):
    print(line)
    OUT.append(line)


def sha256(path):
    h = hashlib.sha256()
    with open(path, "rb") as fh:
        for block in iter(lambda: fh.read(1 << 20), b""):
            h.update(block)
    return h.hexdigest()


def normalized_source(path):
    with open(path, encoding="utf-8-sig") as fh:
        raw = fh.read()
    text = re.sub(r"<script[\s\S]*?</script>|<style[\s\S]*?</style>", " ", raw,
                  flags=re.I)
    text = re.sub(r"<[^>]+>", " ", text)
    return re.sub(r"\s+", " ", html.unescape(text))


@dataclass(frozen=True)
class SourceEvent:
    id: str
    channel: str
    actor: str
    artifact: str
    artifact_sha256: str
    timestamp: str


@dataclass(frozen=True)
class Interpretation:
    id: str
    source_event: str
    source_entry: str
    marker: str
    proposed_output_kind: str
    alternatives_considered: tuple
    interpreter: str
    record_time: str


@dataclass(frozen=True)
class Constraint:
    expressed_by: str
    condition: str
    hardness: str
    scope: str


@dataclass(frozen=True)
class Assertion:
    id: str
    subject: str
    kind: str
    polarity: str
    content: str
    scope: str
    valid_time: str
    record_time: str
    party: str
    authority_basis: str
    source_entry: str
    interpretation: str
    revises: tuple
    derives_from: tuple
    depends_on: tuple
    refines: tuple
    specializes: tuple
    equivalent_to: tuple
    references: tuple


@dataclass(frozen=True)
class InstructionRecord:
    id: str
    source_event: str
    interpretation: str
    content: str
    authority: str


@dataclass(frozen=True)
class ReferenceRecord:
    id: str
    source_event: str
    artifact: str
    artifact_sha256: str


with open(FIXTURE, encoding="utf-8") as fh:
    fixture = json.load(fh)

sources = {}
interpretations = {}
assertions = {}
constraints = {}
source_checks = []


def add_assertion(aid, family, kind, content, party, valid_time, source, interp,
                  scope=None):
    polarity = "factual" if kind in {"observation", "assumption"} else "normative"
    assertion = Assertion(
        aid, family + ":" + aid.split("-")[0], kind, polarity, content,
        scope or family, valid_time, "2026-08-06T20:00:00+05:30", party,
        "issuer/proposer source; records the party claim, not established truth",
        source.id, interp.id, (), (), (), (), (), (), (source.artifact,),
    )
    assertions[aid] = assertion
    if kind in {"requirement", "preference"}:
        constraints["C-" + aid] = Constraint(
            aid, content, "hard" if kind == "requirement" else "soft",
            assertion.scope,
        )
    return assertion


# Twenty retained breadth records, four principal assertions each.
for brief in fixture["briefs"]:
    src_path = os.path.join(P1_BASE, brief["source"]["file"])
    digest_ok = os.path.isfile(src_path) and sha256(src_path) == brief["source"]["sha256"]
    normalized = normalized_source(src_path) if digest_ok else ""
    sid = "SE-" + brief["id"]
    source = SourceEvent(
        sid, "import", brief["party"],
        os.path.relpath(src_path, ROOT).replace("\\", "/"), brief["source"]["sha256"],
        "2026-08-06T20:00:00+05:30",
    )
    sources[sid] = source
    for item in brief["assertions"]:
        marker_ok = item["marker"].casefold() in normalized.casefold()
        source_checks.append(digest_ok and marker_ok)
        iid = "I-" + item["id"]
        interp = Interpretation(
            iid, source.id, brief["source"]["entry"], item["marker"], item["kind"],
            (), "bounded-human-extraction/v2", "2026-08-06T20:00:00+05:30",
        )
        interpretations[iid] = interp
        add_assertion(item["id"], brief["family"], item["kind"], item["content"],
                      brief["party"], brief["document_date"], source, interp)


# Physical anchor adds the four kinds not naturally present in the issuing notices.
anchor_base = os.path.join(ROOT, "evidence", "stage-2", "nzertf")
anchor_specs = [
    ("NZ-ASM", "assumption", "A simulated family of four follows a household schedule.",
     "nist-data-portal-snapshot-2026-08-05.html",
     "53424a331bcc05218c9eeb96aef3e70999c4e13389f98d0943128d2878027d42",
     "simulated family of four", "NIST"),
    ("NZ-PROP", "proposal", "Use appropriately sized window overhangs as a shading means.",
     "bsc-rr-1401-view-snapshot-2026-08-05.html",
     "b8f06fc8a7a9ed836f84eee58d078643b32750c18029d6481737e53b48a90bf9",
     "appropriately sized overhangs", "Building Science Corporation"),
    ("NZ-DEC", "decision", "Favor the porch benefits over maximum winter solar gain.",
     "bsc-rr-1401-view-snapshot-2026-08-05.html",
     "b8f06fc8a7a9ed836f84eee58d078643b32750c18029d6481737e53b48a90bf9",
     "tradeoff was made in favor", "Building Science Corporation"),
    ("NZ-OBS", "observation", "The retained first hourly HRV energy value is 53.63433074951172 Wh.",
     "electrical-hourly-year1-nist.csv",
     "6f85c7466a95472551eda3110fa52d7f50d5cf9be1d88e2da48c625bb15dc30f",
     "53.63433074951172", "NIST measurement custodian"),
]
for aid, kind, content, filename, digest, marker, party in anchor_specs:
    path = os.path.join(anchor_base, filename)
    ok = os.path.isfile(path) and sha256(path) == digest
    normalized = normalized_source(path) if ok else ""
    source_checks.append(ok and marker.casefold() in normalized.casefold())
    sid, iid = "SE-" + aid, "I-" + aid
    source = SourceEvent(sid, "import", party,
                         os.path.relpath(path, ROOT).replace("\\", "/"), digest,
                         "2026-08-06T20:00:00+05:30")
    interp = Interpretation(iid, sid, "retained anchor entry", marker, kind, (),
                            "bounded-human-extraction/v2", "2026-08-06T20:00:00+05:30")
    sources[sid], interpretations[iid] = source, interp
    add_assertion(aid, "physical-facilities", kind, content, party, "Year 1", source, interp,
                  "NZERTF anchor")

# The second Stage 2 anchor is represented with one sourced outcome.
cp_path = os.path.join(ROOT, "evidence", "stage-2", "cpython-free-threading",
                       "pep-0703-5dfac740c0fa88aa03161945cc722e0afcc7921e.rst")
cp_digest = "8e05218aa4295957d64144342bc782a1981138b1d7964fc64197d97fe5e8832c"
cp_marker = "Making the Global Interpreter Lock Optional in CPython"
cp_ok = os.path.isfile(cp_path) and sha256(cp_path) == cp_digest
source_checks.append(cp_ok and cp_marker.casefold() in normalized_source(cp_path).casefold())
cp_source = SourceEvent("SE-CP-ANCHOR", "import", "PEP 703 proposer",
                        os.path.relpath(cp_path, ROOT).replace("\\", "/"), cp_digest,
                        "2026-08-06T20:00:00+05:30")
cp_interp = Interpretation("I-CP-ANCHOR", cp_source.id, "PEP title and abstract", cp_marker,
                           "outcome", (), "bounded-human-extraction/v2",
                           "2026-08-06T20:00:00+05:30")
sources[cp_source.id], interpretations[cp_interp.id] = cp_source, cp_interp
add_assertion("CP-ANCHOR", "software-governance", "outcome",
              "Allow a CPython build to run without the global interpreter lock.",
              "PEP 703 proposer", "2023-01-09", cp_source, cp_interp, "CPython anchor")


R = {}
briefs = fixture["briefs"]
families = ("physical-facilities", "software-governance")
family_counts = {
    family: sum(1 for b in briefs if b["family"] == family)
    for family in families
}
R["C1-source-custody"] = len(source_checks) == 85 and all(source_checks)
emit("C1 exact source hash + assertion marker + anchor checks=%d/%d: %s"
     % (sum(source_checks), len(source_checks), "PASS" if R["C1-source-custody"] else "FAIL"))

required_fields = {
    "id", "subject", "kind", "polarity", "content", "scope", "valid_time",
    "record_time", "party", "authority_basis", "source_entry", "interpretation",
    "revises", "derives_from", "depends_on", "refines", "specializes",
    "equivalent_to", "references",
}
actual_fields = {f.name for f in fields(Assertion)}
immutable = False
try:
    next(iter(assertions.values())).content = "tampered"
except FrozenInstanceError:
    immutable = True
R["C2-envelope"] = required_fields == actual_fields and immutable
emit("C2 complete immutable envelope fields=%d, exact=%s: %s"
     % (len(actual_fields), required_fields == actual_fields,
        "PASS" if R["C2-envelope"] else "FAIL"))

brief_assertions = [a for aid, a in assertions.items() if re.match(r"^[PS]\d{2}-A\d$", aid)]
R["C3-breadth"] = (
    len(briefs) == 20 and family_counts == {"physical-facilities": 8, "software-governance": 12}
    and len(brief_assertions) == 80
    and all(sum(1 for a in brief_assertions if a.id.startswith(b["id"] + "-")) == 4
            for b in briefs)
)
emit("C3 breadth: briefs=%d, families=%s, source-bound assertions=%d: %s"
     % (len(briefs), family_counts, len(brief_assertions), "PASS" if R["C3-breadth"] else "FAIL"))

primary_kinds = {"outcome", "requirement", "preference", "assumption", "proposal",
                 "decision", "observation", "responsibility"}
kind_coverage = {
    family: {a.kind for a in assertions.values() if a.subject.startswith(family + ":")}
    for family in family_counts
}
R["C4-kind-coverage"] = all(kinds == primary_kinds for kinds in kind_coverage.values())
emit("C4 eight primary kinds covered in both families with anchors: %s -> %s"
     % ({family: sorted(kind_coverage[family]) for family in families},
        "PASS" if R["C4-kind-coverage"] else "FAIL"))

R["C5-chain"] = all(
    a.source_entry in sources
    and a.interpretation in interpretations
    and interpretations[a.interpretation].source_event == a.source_entry
    and a.references == (sources[a.source_entry].artifact,)
    for a in assertions.values()
)
emit("C5 assertion -> interpretation -> source event -> exact artifact chain: %s"
     % ("PASS" if R["C5-chain"] else "FAIL"))

# Real direct instruction remains an instruction record. It is not silently accepted as
# a requirement. A local charter reference remains a reference record.
instruction_path = os.path.join(P1_BASE, "owner-instruction-stage4-corrective-audit.txt")
instruction_digest = "0482fb35be964e75a8a6ef2ff156718d8f3e0692f75ee7c2cd8c1116aabb4525"
instruction_text = normalized_source(instruction_path)
se_instruction = SourceEvent("SE-INSTRUCTION", "expression", "Nandha",
                             os.path.relpath(instruction_path, ROOT).replace("\\", "/"),
                             instruction_digest, "2026-08-06T20:00:00+05:30")
i_instruction = Interpretation("I-INSTRUCTION", se_instruction.id, "direct instruction",
                               "correct it one by one", "instruction", ("question",),
                               "bounded-human-extraction/v2", "2026-08-06T20:00:00+05:30")
instruction = InstructionRecord("IR-1", se_instruction.id, i_instruction.id,
                                "audit, correct, rerun, and report", "owner-authorized")

charter_path = os.path.join(ROOT, "docs", "charter", "FOUNDING-CHARTER.md")
charter_digest = "3b6483b467b88d9cb061d252e6b19b2261c7067174bfd189b135713e8901f8d1"
se_reference = SourceEvent("SE-REFERENCE", "reference", "project owner",
                           os.path.relpath(charter_path, ROOT).replace("\\", "/"),
                           charter_digest, "2026-08-06T20:00:00+05:30")
reference = ReferenceRecord("REF-1", se_reference.id, se_reference.artifact, charter_digest)
has_partial_solutions = any(a.kind == "proposal" for a in assertions.values())
responsibility_families = {
    family for family in family_counts
    if any(a.kind == "responsibility" and a.subject.startswith(family + ":")
           for a in assertions.values())
}
R["C6-s1-entries"] = (
    sha256(instruction_path) == instruction_digest
    and "correct it one by one" in instruction_text
    and instruction.source_event == se_instruction.id
    and instruction.id not in assertions
    and sha256(charter_path) == charter_digest
    and reference.artifact == se_reference.artifact
    and has_partial_solutions
    and responsibility_families == set(family_counts)
)
emit("C6 instruction/reference/partial-solution/responsibility coverage: %s"
     % ("PASS" if R["C6-s1-entries"] else "FAIL"))

try:
    Assertion(
        "BAD", "private", "requirement", "normative", "bad", "private", "unknown",
        "2026-08-06T20:00:00+05:30", "tester", "test", "SE", "I", (), (), (), (),
        (), (), (), seat_count=2800,
    )
    rejected_private = False
except TypeError:
    rejected_private = True
private_schema_words = {"room", "window", "pod", "thread", "building", "protocol"}
R["C7-firewall"] = rejected_private and not (actual_fields & private_schema_words)
emit("C7 private-field rejection and neutral schema vocabulary: %s"
     % ("PASS" if R["C7-firewall"] else "FAIL"))

R["C8-depth-boundary"] = fixture["depth"].startswith("Four principal")
emit("C8 depth remains explicit: principal assertions, not full-text or universal coverage: %s"
     % ("PASS" if R["C8-depth-boundary"] else "FAIL"))

overall = all(R.values())
emit()
emit("== E1 RUN 3: %s (%s) ==" % (
    "ALL CORRECTED BOUNDED CHECKS PASS" if overall else "FAILURES PRESENT",
    ", ".join("%s=%s" % (k, "P" if v else "F") for k, v in sorted(R.items())),
))
emit("Supported claim: 20 retained issuer/canonical records and both anchors fit one complete provenance envelope at four-principal-assertion depth. No full-text, scale, or universal-representation claim is made.")

out_path = os.path.join(ROOT, "docs", "experiments", "runs", "E1-RUN-3-output.txt")
with io.open(out_path, "w", encoding="utf-8") as fh:
    fh.write("\n".join(OUT) + "\n")
sys.exit(0 if overall else 1)
