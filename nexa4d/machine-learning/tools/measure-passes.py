"""N7P step 1 - measure tokens and time for every pass, before changing anything.

Reads a saved transcript directory (NNN-request.json / NNN-response.json, exactly as the model client wrote them) and
reports, per call: which pass it was, the prompt and completion tokens the runtime reported, the characters sent, and
the wall time when the runtime reported one. Nothing is estimated: a field the transcript does not carry is left empty.

    python machine-learning/tools/measure-passes.py <transcript-dir> [--out report.json] [--label name]

The pass is identified by the first words of its instruction, so a protocol change does not silently re-label history.
"""
import argparse
import json
import re
import sys
from pathlib import Path

PASSES = [
    ("A1 subject+systems", "Name the thing the request asks for"),
    ("A2 parts", "You are given a physical thing and its systems"),
    ("B1 hierarchy", "You are given the parts of a physical thing, by id. For each part"),
    ("B2 relationships", "You are given the parts of a physical thing, by id. Say how"),
    ("B3 dimensions", "You are given the parts of a physical thing, by id. Suggest the sizes"),
    ("C behaviour", "You are given the parts of a physical thing, by id. Say how it moves"),
    ("R field repair", "Your previous answer left out something"),
    ("R section re-ask", "Your previous answer to this question did not hold together"),
    ("N7R.2 hosting", "You are given one part of a physical thing and, by id, the parts it touches"),
    ("N7R.2 load path", "You are given a part of a physical thing, the part at the bottom"),
    ("N7R.2 repair", "Your previous answer to this question could not be accepted"),
]


def classify(instruction: str) -> str:
    for name, prefix in PASSES:
        if instruction.startswith(prefix):
            return name
    return "unclassified"


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("transcripts")
    ap.add_argument("--out", default="")
    ap.add_argument("--label", default="")
    args = ap.parse_args()

    d = Path(args.transcripts)
    calls = []
    for req_path in sorted(d.glob("*-request.json")):
        res_path = req_path.with_name(req_path.name.replace("-request", "-response"))
        req = json.load(open(req_path, encoding="utf-8"))
        messages = req.get("messages") or req.get("body", {}).get("messages", [])
        instruction = messages[0]["content"] if messages else ""
        user = messages[1]["content"] if len(messages) > 1 else ""
        call = {
            "file": req_path.name, "pass": classify(instruction),
            "instruction_chars": len(instruction), "user_chars": len(user),
            "max_tokens": req.get("max_tokens") or req.get("body", {}).get("max_tokens"),
        }
        if res_path.exists():
            res = json.load(open(res_path, encoding="utf-8"))
            call["http_status"] = res.get("http_status")
            call["error"] = res.get("error", "")
            raw = res.get("raw", "")
            try:
                body = json.loads(raw)
                usage = body.get("usage", {})
                call["prompt_tokens"] = usage.get("prompt_tokens")
                call["completion_tokens"] = usage.get("completion_tokens")
                call["total_tokens"] = usage.get("total_tokens")
                call["cached_tokens"] = usage.get("prompt_tokens_details", {}).get("cached_tokens")
                content = body.get("choices", [{}])[0].get("message", {}).get("content", "")
                call["answer_chars"] = len(content)
            except Exception:
                call["prompt_tokens"] = call["completion_tokens"] = None
            for key in ("seconds", "elapsed_s", "duration_s", "ms"):
                if key in res:
                    call["seconds_reported"] = res[key]
        calls.append(call)

    per_pass = {}
    for c in calls:
        p = per_pass.setdefault(c["pass"], {"calls": 0, "prompt_tokens": 0, "completion_tokens": 0, "instruction_chars": 0, "user_chars": 0, "answer_chars": 0})
        p["calls"] += 1
        for k in ("prompt_tokens", "completion_tokens", "instruction_chars", "user_chars", "answer_chars"):
            v = c.get(k)
            if isinstance(v, int):
                p[k] += v

    total_completion = sum(p["completion_tokens"] for p in per_pass.values())
    total_prompt = sum(p["prompt_tokens"] for p in per_pass.values())
    report = {"transcripts": str(d), "label": args.label, "calls": calls, "per_pass": per_pass,
              "totals": {"calls": len(calls), "prompt_tokens": total_prompt, "completion_tokens": total_completion}}
    if args.out:
        Path(args.out).parent.mkdir(parents=True, exist_ok=True)
        json.dump(report, open(args.out, "w", encoding="utf-8"), indent=1)

    print(f"{d}  ({args.label})" if args.label else str(d))
    print(f"{'pass':22s} {'calls':>5s} {'prompt':>8s} {'answer':>8s} {'instr ch':>9s} {'user ch':>9s}")
    for name, _ in PASSES + [("unclassified", "")]:
        if name not in per_pass:
            continue
        p = per_pass[name]
        print(f"{name:22s} {p['calls']:5d} {p['prompt_tokens']:8d} {p['completion_tokens']:8d} {p['instruction_chars']:9d} {p['user_chars']:9d}")
    print(f"{'TOTAL':22s} {len(calls):5d} {total_prompt:8d} {total_completion:8d}")
    if args.out:
        print(f"-> {args.out}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
