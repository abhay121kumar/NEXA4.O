"""The verdict of every NEXA test case, one line each, as an online judge gives it (the owner, 2026-11-07: "list of test
cases in one script, after every change it will go through, like leetcode, codeforces").

Reads a result folder of qa/tools/acceptance-journeys.ps1 (SUMMARY.md and one result-<case>-<size>.json per run, written by
qa/tools/judge-acceptance.py) and prints, for each case at each window size:

    Accepted                      every check of the case passed
    Wrong answer on step N "..."  the first check that failed, what was expected and what NEXA did
    Runtime error                 the app gave no line for a step (it stopped, or the step never ran)
    Time limit exceeded           the watchdog stopped the app

and the total. Writes VERDICT.md beside SUMMARY.md. Exit 0 only when every case is Accepted.

Run: python -I qa/tools/test-cases-verdict.py <result folder> <spec file>
"""
import json
import re
import sys
from pathlib import Path

sys.stdout.reconfigure(encoding="utf-8")


def summary_rows(folder):
    """(case, asked size, drawn size, model, verdict text, app log, pictures) from SUMMARY.md's table."""
    rows = []
    path = folder / "SUMMARY.md"
    if not path.exists():
        return rows
    for line in path.read_text(encoding="utf-8", errors="replace").splitlines():
        cells = [c.strip() for c in line.strip().strip("|").split("|")]
        if len(cells) == 7 and cells[0] not in ("journey", "---") and not cells[0].startswith("-"):
            rows.append(cells)
    return rows


def first_failure(result):
    for r in result.get("rows", []):
        if not r.get("pass"):
            return r
    return None


def verdict_of(folder, case, size, verdict_text):
    if "(watchdog)" in verdict_text:
        return "Time limit exceeded", verdict_text
    res_path = folder / f"result-{case}-{size}.json"
    if not res_path.exists():
        return "Runtime error", "the judge wrote no result (the app or the judge stopped)"
    result = json.loads(res_path.read_text(encoding="utf-8"))
    checks, failed = result.get("checks", 0), result.get("failed", 0)
    if result.get("passed"):
        return "Accepted", f"{checks} of {checks} checks"
    f = first_failure(result)
    if f and (f["what"] in ("the step ran", "the step settled", "the request settled")):
        return "Runtime error", f"{f['where']}: {f['what']} - {f['detail']} ({failed} of {checks} checks failed)"
    where = f["where"] if f else "?"
    return f"Wrong answer on {where}", f"expected: {f['what'] if f else '?'}; NEXA: {(f['detail'] if f else '')[:220]} ({failed} of {checks} checks failed)"


def main():
    folder, spec_file = Path(sys.argv[1]), Path(sys.argv[2])
    spec = json.loads(spec_file.read_text(encoding="utf-8"))
    known = {j["id"]: j for j in spec.get("journeys", [])}
    rows = summary_rows(folder)
    out = [f"# NEXA test cases: {folder.name}", "", f"Cases: `{spec_file}`", "",
           "| # | case | from | size | model | verdict | detail |", "|---|---|---|---|---|---|---|"]
    accepted = 0
    print(f"NEXA test cases - {folder.name} - {len(rows)} runs of {len(known)} cases")
    for n, (case, size, drawn, model, verdict_text, log, pics) in enumerate(rows, start=1):
        verdict, detail = verdict_of(folder, case, size, verdict_text)
        accepted += verdict == "Accepted"
        source = (known.get(case, {}).get("source") or known.get(case, {}).get("what") or "")[:80]
        print(f"Case {n:>2}  {case:<34} {size:<10} {model:<5} {verdict}  - {detail}")
        out.append(f"| {n} | {case} | {source} | {size} (drawn {drawn}) | {model} | **{verdict}** | {detail.replace('|', '/')} |")
    missing = [c for c in known if not any(r[0] == c for r in rows)]
    for c in missing:
        print(f"Case --  {c:<34} not run")
        out.append(f"| - | {c} | | | | **not run** | |")
    total = len(rows)
    done = total > 0 and accepted == total and not missing
    line = f"Result: {accepted} of {total} accepted" + ("" if not missing else f", {len(missing)} not run") + (" - every case passes" if done else " - NOT DONE: development is not complete until every case is Accepted")
    print(line)
    out += ["", line, ""]
    (folder / "VERDICT.md").write_text("\n".join(out), encoding="utf-8")
    return 0 if done else 1


if __name__ == "__main__":
    sys.exit(main())
