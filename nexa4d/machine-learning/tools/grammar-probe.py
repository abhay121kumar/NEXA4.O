"""Probe how the local runtime's JSON-schema grammar treats a contract field, and keep everything.

The first probe of 2026-09-11 established that llama.cpp turns the pattern "^$|^[a-z]...$" into a grammar that forces a
literal '^' before an id and a literal '$' for the empty case - and kept only the server's timing log, which proves
nothing on its own. This one keeps, under logs/probe/grammar-probe/<stamp>/ on D:, for every request: the schema, the
prompt, the full request body, the raw HTTP response, the elapsed time; and once per run: the runtime path and version,
the weights path and SHA-256, the exit status of every call. The summary table is printed and saved.

    python machine-learning/tools/grammar-probe.py [--model 3b|7b] [--port 8099]
"""

import argparse, hashlib, json, subprocess, sys, time, urllib.error, urllib.request
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
TOOLCHAIN = ROOT / "machine-learning" / "toolchain"   # the local runtime and weights, inside the project (2026-11-11)
SERVER = TOOLCHAIN / "llama.cpp" / "llama-server.exe"
MODELS = {"3b": TOOLCHAIN / "models" / "qwen2.5-3b-instruct-q4_k_m.gguf", "7b": TOOLCHAIN / "models" / "qwen2.5-7b-instruct-q4_k_m.gguf"}

SLUG = "[a-z][a-z0-9_]{0,58}[a-z0-9]"
VARIANTS = {
    "anchored_alternation_as_shipped": {"type": "string", "pattern": f"^$|^{SLUG}$"},
    "optional_group": {"type": "string", "pattern": f"^({SLUG})?$"},
    "enum_of_ids": {"type": "string", "enum": ["", "cylinder", "crankshaft"]},
}
PROMPTS = {
    "piston": "The piston of an engine: give its parent (the part it is mounted in, or empty if none) and what drives it (a part id or empty). Ids: cylinder, crankshaft.",
    "crankshaft_prime_mover": "The crankshaft is a prime mover: it has no parent and nothing drives it. Ids: cylinder, piston.",
}


def sha256(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(1 << 22), b""):
            h.update(chunk)
    return h.hexdigest()


def wait_ready(port, timeout_s):
    deadline = time.time() + timeout_s
    while time.time() < deadline:
        try:
            with urllib.request.urlopen(f"http://127.0.0.1:{port}/health", timeout=3) as r:
                if json.load(r).get("status") == "ok":
                    return True
        except Exception:
            pass
        time.sleep(2)
    return False


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--model", default="3b", choices=list(MODELS))
    ap.add_argument("--port", type=int, default=8099)
    args = ap.parse_args()
    model = MODELS[args.model]
    stamp = time.strftime("%Y%m%d-%H%M%S")
    out = ROOT / "logs" / "probe" / "grammar-probe" / stamp
    out.mkdir(parents=True, exist_ok=True)
    version = subprocess.run([str(SERVER), "--version"], capture_output=True, text=True).stdout.strip() or subprocess.run([str(SERVER), "--version"], capture_output=True, text=True).stderr.strip()
    summary = {"schema": "nexa.grammar-probe.v1", "written_utc": time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime()),
               "runtime": str(SERVER), "runtime_version": version, "runtime_sha256": sha256(SERVER),
               "weights": str(model), "weights_sha256": sha256(model), "calls": []}
    subprocess.run(["taskkill", "/F", "/IM", "llama-server.exe"], capture_output=True)
    server_log = (out / "llama-server.log").open("wb")
    proc = subprocess.Popen([str(SERVER), "-m", str(model), "--host", "127.0.0.1", "--port", str(args.port), "-c", "2048", "-t", "8", "--jinja", "--no-warmup"],
                            stdout=server_log, stderr=subprocess.STDOUT)
    try:
        if not wait_ready(args.port, 600):
            summary["error"] = "server never became ready"
            return finish(out, summary, 2)
        n = 0
        for vname, field in VARIANTS.items():
            for pname, prompt in PROMPTS.items():
                n += 1
                schema = {"type": "object", "additionalProperties": False, "required": ["parent", "driven_by"],
                          "properties": {"parent": field, "driven_by": field}}
                body = {"messages": [{"role": "system", "content": "Answer with the JSON document only."}, {"role": "user", "content": prompt}],
                        "response_format": {"type": "json_schema", "json_schema": {"name": "probe", "strict": True, "schema": schema}},
                        "temperature": 0.0, "max_tokens": 60}
                (out / f"{n:02d}-request.json").write_text(json.dumps({"variant": vname, "prompt_name": pname, "schema": schema, "prompt": prompt, "body": body}, indent=1), encoding="utf-8")
                t0 = time.time(); status = None; raw = ""; content = None; err = None
                try:
                    req = urllib.request.Request(f"http://127.0.0.1:{args.port}/v1/chat/completions", data=json.dumps(body).encode(), headers={"Content-Type": "application/json"})
                    with urllib.request.urlopen(req, timeout=600) as r:
                        status = r.status; raw = r.read().decode("utf-8", "replace")
                    content = json.loads(raw)["choices"][0]["message"]["content"]
                except urllib.error.HTTPError as e:
                    status = e.code; raw = e.read().decode("utf-8", "replace"); err = str(e)
                except Exception as e:
                    err = f"{type(e).__name__}: {e}"
                (out / f"{n:02d}-response.json").write_text(json.dumps({"http_status": status, "seconds": round(time.time() - t0, 1), "error": err, "raw": raw}, indent=1), encoding="utf-8")
                call = {"n": n, "variant": vname, "prompt": pname, "http_status": status, "seconds": round(time.time() - t0, 1), "content": content, "error": err}
                summary["calls"].append(call)
                print(f"  {vname:<32} {pname:<24} -> {content if content is not None else err}", flush=True)
        return finish(out, summary, 0)
    finally:
        proc.terminate()
        try:
            proc.wait(timeout=30)
        except subprocess.TimeoutExpired:
            proc.kill()
        server_log.close()


def finish(out, summary, code):
    summary["exit_status"] = code
    (out / "summary.json").write_text(json.dumps(summary, indent=1), encoding="utf-8")
    print(f"probe kept under {out}")
    return code


if __name__ == "__main__":
    sys.exit(main())
