from __future__ import annotations

import hashlib
import json
from datetime import datetime, timezone
from pathlib import Path


ROOT=Path(__file__).resolve().parents[3]; STAGE=ROOT/"experiments/stage9/recorded-reality"; OUT=STAGE/"STAGE-9-V0.5-OVERLAY-FREEZE-MANIFEST.json"
RECIPE={"algorithm":"SHA-256","file_order":"files array order","line_encoding":"UTF-8","line_format":"path + NUL + decimal byte length + NUL + uppercase SHA-256 + LF","aggregate":"SHA-256 of concatenated line bytes"}
PATHS=[
"docs/research/purpose-to-reality/STAGE-9-OWNER-DIRECTION-V0.5-CORRECTION-2026-08-20.md",
"docs/research/purpose-to-reality/STAGE-9-PROMOTION-SCOPE-v0.1.md",
"experiments/stage9/recorded-reality/stage9_guardrails_v05.py",
"experiments/stage9/recorded-reality/test_stage9_guardrails_v05.py",
"experiments/stage9/recorded-reality/start_run_v05.py",
"experiments/stage9/recorded-reality/build_freeze_manifest_v05.py",
"experiments/stage9/recorded-reality/verify_freeze_v05.py",
"experiments/stage9/recorded-reality/stage9_result_v05.py",
"experiments/stage9/recorded-reality/verify_stage9_result_v05.py",
"experiments/stage9/recorded-reality/STAGE-9-PRE-RUN-FREEZE-MANIFEST-v0.4.json",
"experiments/stage9/recorded-reality/run-v0.4/STAGE-9-RUN-MANIFEST-v0.4.json",
"experiments/stage9/recorded-reality/run-v0.4/RECORDED-REALITY-STATE-v0.4.json",
"experiments/stage9/recorded-reality/run-v0.4/LANE-A-ASSERTIONS-v0.4.json",
"experiments/stage9/recorded-reality/run-v0.4/LANE-B-EVIDENCE-PACKAGE-v0.4.json",
"experiments/stage9/recorded-reality/run-v0.4/LANE-B-GRADE-RESULT-v0.4.json",
"experiments/stage9/recorded-reality/pre-live-v0.4/P5-GRADE-RULES-v0.4.json",
"experiments/stage9/recorded-reality/pre-live-v0.4/DOMAIN-ERASURE-POLICY-v0.4.json",
]
def h(data:bytes)->str:return hashlib.sha256(data).hexdigest().upper()
rows=[]
for relative in PATHS:
 data=(ROOT/relative).read_bytes(); rows.append({"path":relative,"bytes":len(data),"sha256":h(data)})
lines="".join(f"{r['path']}\0{r['bytes']}\0{r['sha256']}\n" for r in rows).encode()
value={"schema_version":"stage9-v0.5-overlay-freeze","status":"FROZEN_BEFORE_V0.5_OVERLAY_STAGE9_OPEN","freeze_created_at_utc":datetime.now(timezone.utc).isoformat().replace("+00:00","Z"),"aggregate_recipe":RECIPE,"files":rows,"file_count":len(rows),"total_bytes":sum(r["bytes"] for r in rows),"aggregate_sha256":h(lines),"run_outputs_excluded":["experiments/stage9/recorded-reality/run-v0.5/**"],"does_not_authorize":["stronger grades","Stage 9 closure","Stage 10","brief release"]}
OUT.write_text(json.dumps(value,sort_keys=True,separators=(",",":"))+"\n",encoding="utf-8",newline="\n"); print(json.dumps({"status":value["status"],"files":len(rows),"manifest_sha256":h(OUT.read_bytes())},sort_keys=True))
