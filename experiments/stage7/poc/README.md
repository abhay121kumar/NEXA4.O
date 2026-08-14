# Stage 7 visible NEXA PoC

**NON-EVALUATED POC — FOUR FIXED REPRESENTATIVE CASES — NOT C4/C9 OR 99% PROOF**

Run from the repository root:

```powershell
python -B experiments\stage7\poc\server.py --judgments experiments\stage7\poc\runs\poc-judgments.jsonl
```

Open the exact `http://127.0.0.1:<port>` URL printed after startup. The default
`--port 0` asks Windows for an available local port; an explicit port from 1024 to
65535 is also accepted. Stop with Ctrl+C. The server binds only to localhost, uses
the Python standard library, makes no external requests, and appends human
PASS/FIX/HOLD judgments only to the specified project-local JSONL file.

## Honest scope

The interface runs exactly four frozen public-corpus cases: direct fact,
relationship, missing evidence/HOLD, and an authority/status boundary. “Search” is a
deterministic token match over the four entries in `cases-v0.1.json`; it is not a
claim of general corpus retrieval.

The `.txt` files are frozen deterministic search indexes with form-feed page
boundaries. Each evidence card identifies and opens its corresponding retained PDF
as the authoritative source. Startup verifies both index and PDF hashes, then checks
every short excerpt/support anchor against both the index page and text operands in
the same authoritative PDF page. The built-in verifier is intentionally limited to
these two text-native PDFs; it is not a general PDF parser.

Run focused tests:

```powershell
python -B experiments\stage7\poc\test_poc.py
```

Limitations: four fixed questions, two declared public sources, deterministic lexical
retrieval, no model, no broad corpus ingestion, no private or evaluated data, and no
production authority or automated acceptance.
