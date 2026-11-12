"""Benchmark the local models already on this machine through NEXA's own understanding path.

The question is not "does a model run" - it is "can a model supply the knowledge NEXA does not have, correctly, in the
time a person will wait". So the bench drives the product code, not a hand-rolled request: for every frozen prompt it
runs the CLI's `understand` (the same NexaApplication, contracts, validator and repair the Studio uses) against a
llama-server it starts itself, saves the understanding, and scores it with the frozen outcome evaluator. The
expectations are never shown to the model.

Uses the llama.cpp runtime and weights in the project's machine-learning/toolchain folder. Nothing is downloaded.
The 3B's licence is Qwen Research (non-commercial): internal research only, never shipped.

    python machine-learning/tools/local-model-bench.py [--models 3b,7b] [--cases four-stroke-engine,knee] [--port 8099]
"""

import argparse, json, os, socket, subprocess, sys, time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
TOOLCHAIN = ROOT / "machine-learning" / "toolchain"   # the local runtime and weights, inside the project (2026-11-11)
SERVER = TOOLCHAIN / "llama.cpp" / "llama-server.exe"
MODELS = {
    "3b": (TOOLCHAIN / "models" / "qwen2.5-3b-instruct-q4_k_m.gguf", "Qwen Research (non-commercial)"),
    "7b": (TOOLCHAIN / "models" / "qwen2.5-7b-instruct-q4_k_m.gguf", "Apache-2.0"),
}
CLI = ROOT / "builds" / "windows-x64" / "release" / "bin" / "nexa.exe"
PROMPTS = ROOT / "qa" / "tests" / "prompts" / "PHYSICAL-DECOMPOSITION-FROZEN-v1.json"
OUT_DIR = ROOT / "builds" / "bench"
LOG_DIR = ROOT / "logs" / "bench"

sys.path.insert(0, str(ROOT / "qa" / "tools"))   # the evaluator lives with QA
import importlib
evaluate_outcome = importlib.import_module("evaluate-outcome")


def free_port(port):
    """A terminated llama-server can hold its port for a while, and the next model then never binds."""
    subprocess.run(["taskkill", "/F", "/IM", "llama-server.exe"], capture_output=True)
    for _ in range(40):
        with socket.socket() as s:
            if s.connect_ex(("127.0.0.1", port)) != 0:
                return
        time.sleep(1)


def wait_for(port, timeout_s):
    """The server answers 503 'Loading model' long before it is ready, so health has to say ok."""
    import urllib.request
    deadline = time.time() + timeout_s
    while time.time() < deadline:
        try:
            with urllib.request.urlopen(f"http://127.0.0.1:{port}/health", timeout=3) as r:
                if json.load(r).get("status") == "ok":
                    return True
        except Exception:
            pass
        time.sleep(3)
    return False


def run_case(tag, model_path, port, case):
    """One prompt through the CLI. Returns the row for the report."""
    out_json = OUT_DIR / f"{tag}-{case['id']}.json"
    log = LOG_DIR / f"bench-{tag}-{case['id']}.log"
    if out_json.exists():
        out_json.unlink()
    env = dict(os.environ)
    env["NEXA_LLAMA_SERVER"] = str(SERVER)
    env["NEXA_MODEL_GGUF"] = str(model_path)
    env["NEXA_MODEL_PORT"] = str(port)
    transcript = LOG_DIR / "transcripts" / f"{tag}-{case['id']}"
    if transcript.exists():
        for old in transcript.iterdir(): old.unlink()
    transcript.mkdir(parents=True, exist_ok=True)
    env["NEXA_MODEL_TRANSCRIPT"] = str(transcript)
    started = time.time()
    with log.open("w", encoding="utf-8") as lf:
        proc = subprocess.run([str(CLI), "understand", case["prompt"], str(out_json)], stdout=lf, stderr=subprocess.STDOUT,
                              env=env, cwd=str(ROOT), timeout=3600)
    wall = time.time() - started
    row = {"id": case["id"], "prompt": case["prompt"], "wall_seconds": round(wall, 1), "cli_exit": proc.returncode, "log": str(log.relative_to(ROOT)),
           "transcript": str(transcript.relative_to(ROOT)), "transcript_calls": len(list(transcript.glob("*-request.json")))}
    if not out_json.exists():
        row["error"] = "no understanding was saved; see the log"
        return row
    g = json.loads(out_json.read_text(encoding="utf-8"))
    row.update({
        "understanding": str(out_json.relative_to(ROOT)),
        "subject": g.get("subject"), "requested_subject": g.get("requested_subject"),
        "systems": len(g.get("systems", [])), "parts": len(g.get("parts", [])), "part_names": [p.get("name") for p in g.get("parts", [])],
        "parented_parts": sum(1 for p in g.get("parts", []) if p.get("parent")),
        "relationships": len(g.get("relationships", [])), "behaviours": len(g.get("behaviours", [])),
        "cycle_stages": len((g.get("cycle") or {}).get("stages", [])), "dimensions": len(g.get("dimensions", [])),
        "assessment": g.get("assessment"), "removed_information": g.get("removed_information", []),
        "repair_attempts": g.get("repair_attempts"), "field_repairs": g.get("field_repairs"), "section_reasks": g.get("section_reasks"),
        "seconds_to_first_response": g.get("seconds_to_first_response"), "seconds_to_outline": g.get("seconds_to_outline"), "seconds_total": g.get("seconds_total"), "tokens_total": g.get("tokens_total"),
    })
    criteria = evaluate_outcome.evaluate(g, case["expects"])
    row["criteria"] = criteria
    row["criteria_passed"] = sum(1 for c in criteria if c["pass"])
    row["criteria_total"] = len(criteria)
    row["failing"] = [c["name"] for c in criteria if not c["pass"]]
    return row


def run_model(tag, model_path, licence, port, cases):
    if not model_path.exists():
        return {"model": tag, "error": f"missing: {model_path}"}
    log = LOG_DIR / f"llama-server-{tag}.log"
    free_port(port)
    proc = subprocess.Popen(
        [str(SERVER), "-m", str(model_path), "--host", "127.0.0.1", "--port", str(port), "-c", "4096", "-t", "8", "--jinja", "--no-warmup"],
        stdout=log.open("wb"), stderr=subprocess.STDOUT)
    try:
        t0 = time.time()
        if not wait_for(port, 900):
            return {"model": tag, "error": "server never became ready"}
        load_s = time.time() - t0
        rows = []
        for case in cases:
            row = run_case(tag, model_path, port, case)
            rows.append(row)
            print(f"  {tag:>3} {row['id']:<20} outline={row.get('seconds_to_outline', '-'):>6}s total={row.get('seconds_total', '-'):>6}s "
                  f"parts={row.get('parts', '-'):<3} criteria={row.get('criteria_passed', '-')}/{row.get('criteria_total', '-')} "
                  f"subject='{row.get('subject', row.get('error', ''))}'", flush=True)
        return {"model": tag, "weights": model_path.name, "licence": licence, "load_seconds": round(load_s, 1), "cases": rows}
    finally:
        proc.terminate()
        try:
            proc.wait(timeout=30)
        except subprocess.TimeoutExpired:
            proc.kill()
        free_port(port)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--models", default="3b,7b")
    ap.add_argument("--cases", default="")
    ap.add_argument("--port", type=int, default=8099)
    ap.add_argument("--prompts", default=str(PROMPTS), help="frozen prompt file (default: the v1 physical-decomposition file)")
    args = ap.parse_args()
    prompts = Path(args.prompts)
    if not CLI.exists():
        raise SystemExit(f"the CLI is not built: {CLI}")
    OUT_DIR.mkdir(parents=True, exist_ok=True)
    LOG_DIR.mkdir(parents=True, exist_ok=True)

    cases = json.loads(prompts.read_text(encoding="utf-8"))["cases"]
    if args.cases:
        wanted = {c.strip() for c in args.cases.split(",") if c.strip()}
        cases = [c for c in cases if c["id"] in wanted]
    print(f"{len(cases)} frozen prompts through {CLI.name} understand, runtime {SERVER.name}, evaluator evaluate-outcome.py")

    report = {"schema": "nexa.local-model-bench.v2", "written_utc": time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime()),
              "path": "nexa understand -> NexaApplication (outline v2, structure, behaviour, field-level repair) -> evaluate-outcome",
              "runtime": str(SERVER), "prompts": str(prompts.resolve().relative_to(ROOT)), "models": []}
    out = ROOT / "docs" / "results" / f"LOCAL-MODEL-BENCH-{time.strftime('%Y%m%d-%H%M%S')}.json"
    for tag in [t.strip() for t in args.models.split(",") if t.strip()]:
        path, licence = MODELS[tag]
        print(f"\n{tag}: {path.name} ({licence})", flush=True)
        report["models"].append(run_model(tag, path, licence, args.port, cases))
        out.write_text(json.dumps(report, indent=1), encoding="utf-8")    # rewritten after every model, so a stopped run still leaves evidence
        print(f"results so far -> {out}", flush=True)


if __name__ == "__main__":
    sys.exit(main())
