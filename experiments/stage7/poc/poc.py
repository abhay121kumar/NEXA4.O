"""NON-EVALUATED POC: four fixed public engineering cases, offline only."""

from __future__ import annotations

from datetime import datetime, timezone
import hashlib
import json
import os
from pathlib import Path
import re
import threading
from typing import Callable
from uuid import uuid4
import zlib


HERE = Path(__file__).absolute().parent
PROJECT_ROOT = HERE.parents[2]
MANIFEST_PATH = HERE / "cases-v0.1.json"
JUDGMENTS = frozenset({"PASS", "FIX", "HOLD"})
TOKEN = re.compile(r"[a-z0-9]+")
STOP_WORDS = frozenset({"a", "an", "and", "does", "for", "how", "is", "of", "or", "that", "the", "to", "what", "who"})
_JUDGMENT_LOCK = threading.Lock()


class PocIntegrityError(ValueError):
    pass


def _project_path(value: str | Path, label: str) -> Path:
    raw = os.fspath(value)
    if not raw.strip():
        raise PocIntegrityError(f"{label} is required")
    candidate = Path(os.path.abspath(raw))
    root = Path(os.path.abspath(PROJECT_ROOT))
    try:
        inside = os.path.commonpath((os.path.normcase(str(candidate)), os.path.normcase(str(root)))) == os.path.normcase(str(root))
    except ValueError as exc:
        raise PocIntegrityError(f"{label} must be inside {root}") from exc
    if not inside:
        raise PocIntegrityError(f"{label} must be inside {root}")
    return candidate


def _normalized(value: str) -> str:
    return " ".join(value.split())


def _tokens(value: str) -> set[str]:
    return {token for token in TOKEN.findall(value.lower()) if token not in STOP_WORDS}


def _fold(value: str) -> str:
    return "".join(character.lower() for character in value if character.isalnum())


def _pdf_page_texts(data: bytes) -> tuple[str, ...]:
    """Extract ordered text operands from these retained text-native PDFs.

    This intentionally small verifier supports their Flate streams and literal PDF
    strings. It is evidence validation, not a general PDF parser or renderer.
    """

    objects = {
        int(match.group(1)): match.group(2)
        for match in re.finditer(rb"(\d+)\s+0\s+obj(.*?)endobj", data, re.DOTALL)
    }

    def stream_text(reference: int) -> str:
        body = objects.get(reference, b"")
        match = re.search(rb"stream\r?\n(.*?)\r?\nendstream", body, re.DOTALL)
        if match is None:
            return ""
        stream = match.group(1)
        try:
            stream = zlib.decompress(stream)
        except zlib.error:
            pass
        strings = []
        for literal in re.finditer(rb"\((?:\\.|[^\\)])*\)", stream, re.DOTALL):
            value = literal.group(0)[1:-1]
            value = re.sub(rb"\\([()\\])", rb"\1", value)
            value = re.sub(rb"\\[nrtbf]", b" ", value)
            value = re.sub(rb"\\[0-7]{1,3}", b"?", value)
            strings.append(value.decode("windows-1252", errors="replace"))
        return "".join(strings)

    pages = []
    for body in objects.values():
        if not re.search(rb"/Type\s*/Page(?!s)", body):
            continue
        direct = re.search(rb"/Contents\s+(\d+)\s+0\s+R", body)
        if direct:
            references = [int(direct.group(1))]
        else:
            array = re.search(rb"/Contents\s*\[(.*?)\]", body, re.DOTALL)
            references = [] if array is None else [
                int(value) for value in re.findall(rb"(\d+)\s+0\s+R", array.group(1))
            ]
        pages.append("".join(stream_text(reference) for reference in references))
    if not pages:
        raise PocIntegrityError("authoritative PDF has no resolvable pages")
    return tuple(pages)


class PublicDemoIndex:
    """Deterministic search over exactly four declared manifest entries."""

    def __init__(self, manifest_path: str | Path = MANIFEST_PATH) -> None:
        self.manifest_path = _project_path(manifest_path, "manifest_path")
        self.manifest = json.loads(self.manifest_path.read_text(encoding="utf-8"))
        self._sources = {item["source_id"]: item for item in self.manifest["sources"]}
        self._cases = {item["case_id"]: item for item in self.manifest["cases"]}
        self._pages: dict[str, tuple[str, ...]] = {}
        self._pdf_pages: dict[str, tuple[str, ...]] = {}
        self._pdf_bytes: dict[str, bytes] = {}
        self.verification = self._verify()

    @property
    def cases(self) -> tuple[dict, ...]:
        return tuple(self._cases[key] for key in sorted(self._cases))

    def _verify(self) -> dict:
        if self.manifest.get("case_count") != 4 or len(self._cases) != 4:
            raise PocIntegrityError("PoC manifest must contain exactly four cases")
        reports = []
        for source_id, source in self._sources.items():
            index_path = _project_path(PROJECT_ROOT / source["index_path"], "index_path")
            index_data = index_path.read_bytes()
            index_actual = hashlib.sha256(index_data).hexdigest().upper()
            if index_actual != source["index_sha256"]:
                raise PocIntegrityError(f"search index hash mismatch: {source_id}")
            try:
                text = index_data.decode(source["index_encoding"])
            except UnicodeDecodeError as exc:
                raise PocIntegrityError(f"search index encoding mismatch: {source_id}") from exc
            pages = tuple(text.split("\f"))
            self._pages[source_id] = pages
            pdf_path = _project_path(PROJECT_ROOT / source["source_path"], "source_path")
            pdf_data = pdf_path.read_bytes()
            pdf_actual = hashlib.sha256(pdf_data).hexdigest().upper()
            if pdf_actual != source["source_sha256"]:
                raise PocIntegrityError(f"authoritative PDF hash mismatch: {source_id}")
            pdf_pages = _pdf_page_texts(pdf_data)
            self._pdf_pages[source_id] = pdf_pages
            self._pdf_bytes[source_id] = pdf_data
            if _fold(source["title"]) not in _fold(" ".join(pdf_pages)):
                raise PocIntegrityError(f"source title is not present in PDF: {source_id}")
            reports.append(
                {
                    "source_id": source_id,
                    "index_sha256": index_actual,
                    "source_sha256": pdf_actual,
                    "pdf_pages": len(pdf_pages),
                }
            )

        case_reports = []
        for case in self._cases.values():
            source = self._sources.get(case["source_id"])
            if source is None:
                raise PocIntegrityError(f"case source does not resolve: {case['case_id']}")
            pages = self._pages[case["source_id"]]
            page_number = case["page"]
            if not isinstance(page_number, int) or page_number < 1 or page_number > len(pages):
                raise PocIntegrityError(f"case page does not resolve: {case['case_id']}")
            page = _normalized(pages[page_number - 1])
            pdf_pages = self._pdf_pages[case["source_id"]]
            if page_number > len(pdf_pages):
                raise PocIntegrityError(f"case PDF page does not resolve: {case['case_id']}")
            pdf_page = _fold(pdf_pages[page_number - 1])
            for anchor in [case["evidence_excerpt"], *case["support_anchors"]]:
                if _normalized(anchor) not in page:
                    raise PocIntegrityError(f"case anchor missing in index page: {case['case_id']}")
                if _fold(anchor) not in pdf_page:
                    raise PocIntegrityError(f"case anchor missing in PDF page: {case['case_id']}")
            pdf_full = _fold(" ".join(pdf_pages))
            if _fold(case["revision"]) not in pdf_full or _fold(case["time"]) not in pdf_full:
                raise PocIntegrityError(f"revision/time anchor missing in PDF: {case['case_id']}")
            case_reports.append(
                {"case_id": case["case_id"], "page": page_number, "anchors_verified": len(case["support_anchors"]) + 1}
            )
        return {"status": "PASS", "sources": reports, "cases": case_reports}

    def search(self, question: str) -> list[dict]:
        query_tokens = _tokens(question)
        ranked = []
        for case in self._cases.values():
            indexed = _tokens(" ".join([case["question"], case["interpretation"], *case["search_terms"]]))
            ranked.append(
                {
                    "case_id": case["case_id"],
                    "matched_terms": sorted(query_tokens & indexed),
                    "score": len(query_tokens & indexed),
                }
            )
        return sorted(ranked, key=lambda item: (-item["score"], item["case_id"]))

    def run_case(self, case_id: str) -> dict:
        if case_id not in self._cases:
            raise PocIntegrityError("unknown fixed PoC case")
        case = self._cases[case_id]
        source = self._sources[case["source_id"]]
        search_results = self.search(case["question"])
        if search_results[0]["case_id"] != case_id:
            raise PocIntegrityError("declared demo search did not retrieve the selected case first")
        evidence = {
            "excerpt": case["evidence_excerpt"],
            "excerpt_provenance": "Extracted search text corroborated against authoritative PDF page content",
            "full_source_drill_down": f"/api/source-page?case_id={case_id}",
            "authoritative_pdf": f"/api/source-pdf?source_id={case['source_id']}",
            "limitations": case["limitations"],
            "page": case["page"],
            "revision": case["revision"],
            "index_path": source["index_path"],
            "index_sha256": source["index_sha256"],
            "source_sha256": source["source_sha256"],
            "source": source["title"],
            "source_path": source["source_path"],
            "time": case["time"],
        }
        panel = {
            "answer": case["answer"],
            "authority_boundary": case["authority_boundary"],
            "evidence": evidence,
            "outcome": case["outcome"],
        }
        return {
            "banner": "NON-EVALUATED POC — 4 FIXED REPRESENTATIVE CASES",
            "case_id": case_id,
            "case_type": case["case_type"],
            "pipeline": [
                {"stage": "USER_QUESTION", "value": case["question"]},
                {"stage": "INTERPRETATION", "value": case["interpretation"]},
                {
                    "stage": "EVIDENCE_SEARCH",
                    "scope": "DETERMINISTIC_SEARCH_OVER_4_DECLARED_INDEX_ENTRIES",
                    "results": search_results,
                },
                {"stage": "EVIDENCE_ASSEMBLY", "value": evidence},
                {"stage": "ANSWER_PANEL", "value": panel},
                {"stage": "HUMAN_JUDGMENT", "allowed": sorted(JUDGMENTS)},
            ],
            "panel": panel,
            "question": case["question"],
        }

    def source_page(self, case_id: str) -> dict:
        case = self._cases.get(case_id)
        if case is None:
            raise PocIntegrityError("unknown fixed PoC case")
        return {
            "case_id": case_id,
            "page": case["page"],
            "source_id": case["source_id"],
            "text": self._pages[case["source_id"]][case["page"] - 1],
        }

    def source_pdf(self, source_id: str) -> bytes:
        if source_id not in self._pdf_bytes:
            raise PocIntegrityError("unknown source")
        return self._pdf_bytes[source_id]


def record_judgment(
    *, case_id: str, judgment: str, reason: str, output_path: str | Path,
    known_at: Callable[[], datetime] = lambda: datetime.now(timezone.utc),
) -> dict:
    if judgment not in JUDGMENTS:
        raise PocIntegrityError("judgment must be PASS, FIX, or HOLD")
    if not reason.strip():
        raise PocIntegrityError("judgment reason is required")
    if case_id not in {case["case_id"] for case in PublicDemoIndex().cases}:
        raise PocIntegrityError("unknown fixed PoC case")
    timestamp = known_at()
    if timestamp.tzinfo is None or timestamp.utcoffset() != timezone.utc.utcoffset(timestamp):
        raise PocIntegrityError("judgment clock must return UTC")
    record = {
        "artifact_type": "NON_EVALUATED_POC_HUMAN_JUDGMENT",
        "case_id": case_id,
        "event_id": str(uuid4()),
        "judgment": judgment,
        "known_at_utc": timestamp.astimezone(timezone.utc).isoformat(timespec="microseconds").replace("+00:00", "Z"),
        "reason": reason.strip(),
        "schema_version": "0.1",
    }
    target = _project_path(output_path, "judgment_path")
    target.parent.mkdir(parents=True, exist_ok=True)
    line = json.dumps(record, ensure_ascii=False, sort_keys=True, separators=(",", ":")) + "\n"
    with _JUDGMENT_LOCK:
        with target.open("a", encoding="utf-8", newline="\n") as handle:
            handle.write(line)
            handle.flush()
            os.fsync(handle.fileno())
    return record
