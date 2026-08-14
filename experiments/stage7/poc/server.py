"""Localhost-only stdlib server for the NON-EVALUATED Stage 7 PoC."""

from __future__ import annotations

import argparse
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import json
from pathlib import Path
from urllib.parse import parse_qs, urlparse

from poc import HERE, PocIntegrityError, PublicDemoIndex, _project_path, record_judgment


STATIC_TYPES = {"index.html": "text/html; charset=utf-8", "app.js": "text/javascript; charset=utf-8", "styles.css": "text/css; charset=utf-8"}


def validate_port(port: int) -> int:
    if port != 0 and not 1024 <= port <= 65535:
        raise PocIntegrityError("port must be 0 (automatic) or between 1024 and 65535")
    return port


def handler_factory(index: PublicDemoIndex, judgment_path: Path):
    class Handler(BaseHTTPRequestHandler):
        server_version = "NEXA-PoC/0.1"

        def log_message(self, format, *args):
            print(f"{self.address_string()} - {format % args}")

        def _json(self, status: int, value: object) -> None:
            body = json.dumps(value, ensure_ascii=False, sort_keys=True).encode("utf-8")
            self.send_response(status)
            self.send_header("Content-Type", "application/json; charset=utf-8")
            self.send_header("Content-Length", str(len(body)))
            self.send_header("Cache-Control", "no-store")
            self.end_headers()
            self.wfile.write(body)

        def do_GET(self):
            parsed = urlparse(self.path)
            try:
                if parsed.path == "/api/cases":
                    self._json(200, {
                        "banner": "NON-EVALUATED POC — 4 FIXED REPRESENTATIVE CASES",
                        "cases": [{"case_id": item["case_id"], "case_type": item["case_type"], "question": item["question"]} for item in index.cases],
                        "verification": index.verification,
                    })
                    return
                if parsed.path == "/api/run":
                    self._json(200, index.run_case(parse_qs(parsed.query).get("case_id", [""])[0]))
                    return
                if parsed.path == "/api/source-page":
                    self._json(200, index.source_page(parse_qs(parsed.query).get("case_id", [""])[0]))
                    return
                if parsed.path == "/api/source-pdf":
                    source_id = parse_qs(parsed.query).get("source_id", [""])[0]
                    # Serve the exact bytes verified and cached at startup.
                    data = index.source_pdf(source_id)
                    self.send_response(200)
                    self.send_header("Content-Type", "application/pdf")
                    self.send_header("Content-Length", str(len(data)))
                    self.send_header("Content-Disposition", "inline")
                    self.end_headers()
                    self.wfile.write(data)
                    return
                name = "index.html" if parsed.path == "/" else parsed.path.removeprefix("/")
                if name not in STATIC_TYPES:
                    self._json(404, {"error": "not found"})
                    return
                body = (HERE / "static" / name).read_bytes()
                self.send_response(200)
                self.send_header("Content-Type", STATIC_TYPES[name])
                self.send_header("Content-Length", str(len(body)))
                self.send_header("Cache-Control", "no-store")
                self.end_headers()
                self.wfile.write(body)
            except (PocIntegrityError, KeyError, ValueError) as exc:
                self._json(400, {"error": str(exc)})

        def do_POST(self):
            if urlparse(self.path).path != "/api/judgments":
                self._json(404, {"error": "not found"})
                return
            try:
                length = int(self.headers.get("Content-Length", "0"))
                if length <= 0 or length > 65536:
                    raise PocIntegrityError("invalid request size")
                raw = json.loads(self.rfile.read(length).decode("utf-8"))
                record = record_judgment(
                    case_id=raw["case_id"], judgment=raw["judgment"],
                    reason=raw["reason"], output_path=judgment_path,
                )
                self._json(201, record)
            except (PocIntegrityError, KeyError, ValueError, json.JSONDecodeError) as exc:
                self._json(400, {"error": str(exc)})

    return Handler


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", type=int, default=0, help="0 selects an available localhost port")
    parser.add_argument("--judgments", default=str(HERE / "runs" / "poc-judgments.jsonl"))
    args = parser.parse_args()
    try:
        port = validate_port(args.port)
    except PocIntegrityError as exc:
        parser.error(str(exc))
    judgment_path = _project_path(args.judgments, "judgment_path")
    index = PublicDemoIndex()
    server = ThreadingHTTPServer(("127.0.0.1", port), handler_factory(index, judgment_path))
    actual_port = server.server_address[1]
    print("NON-EVALUATED POC — 4 fixed cases; deterministic 4-entry public demo index.")
    print(f"Open http://127.0.0.1:{actual_port} (Ctrl+C to stop).")
    print(f"Human judgments append to: {judgment_path}")
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        print("Stopping.")
    finally:
        server.server_close()
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
