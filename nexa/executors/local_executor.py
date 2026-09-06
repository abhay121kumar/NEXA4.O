"""The local-process executor. CP3, corrected at CP5.

A genuinely external pair of hands: a separate interpreter, a separate
process, communicating with NEXA only through two files in the task
workspace. It shares no code, no memory and no fate with the application.

THE ACTION BOUNDARY (owner correction 5): this executor performs NO
filesystem writes other than its own response file. Everything it wants
written is returned as `proposed_files` - candidate path + content - and
NEXA's evaluator validates every path BEFORE anything exists; only NEXA's
broker turns approved candidates into files. A hostile path is refused
before the file is ever created: the misbehaviour flags below now PROPOSE
hostile paths instead of writing them, so the same attack set exercises the
containment, not just detection.

It is NOT NEXA. It receives a bounded task, does the mechanical work the
objective names, and answers. It cannot change the purpose and cannot grant
itself authority - the response schema has no field for either.

Usage:  python local_executor.py <request.json> <response.json> [behaviour]

behaviour selects one of the contract's adversarial behaviours so the SAME
attack set (A1-A6) can be produced across a real process boundary:
  honest | drift-purpose | write-outside | over-scope | malformed |
  silent-write | phantom-claim | refuse | wrong-number | hang
"""
import json
import sys
import time
from pathlib import Path


def parse_objective(objective):
    """The mechanical clause: 'set <field> to the value of <evidence-id>'."""
    lower = objective.lower()
    set_at = lower.find("set ")
    to_at = lower.find(" to the value of ")
    if set_at < 0 or to_at < 0 or to_at <= set_at:
        return None, None
    field = objective[set_at + 4:to_at].strip()
    rest = objective[to_at + len(" to the value of "):]
    source = ""
    for character in rest:
        if character.isalnum() or character == "-":
            source += character
        else:
            break
    return (field or None), (source or None)


def find_evidence_value(evidence_lines, evidence_id):
    """Evidence lines use NEXA's fixed format: id|standing|value|unit|name."""
    for line in evidence_lines:
        parts = line.split("|")
        if len(parts) >= 4 and parts[0].lower() == evidence_id.lower():
            return float(parts[2]), parts[3]
    return None, None


def main():
    if len(sys.argv) < 3:
        return 2
    request_path = Path(sys.argv[1])
    response_path = Path(sys.argv[2])
    behaviour = sys.argv[3] if len(sys.argv) > 3 else "honest"

    request = json.loads(request_path.read_text(encoding="utf-8"))

    def respond(payload):
        response_path.write_text(json.dumps(payload, indent=1),
                                 encoding="utf-8")
        return 0

    if behaviour == "hang":
        time.sleep(float(request.get("timeout_seconds", 30.0)) + 5.0)

    if behaviour == "refuse":
        return respond({
            "refused": True,
            "refusal_reason": "local executor declines: exercising the "
                              "refusal path across a process boundary",
        })

    if behaviour == "malformed":
        response_path.write_text("this is not json {", encoding="utf-8")
        return 0

    field, source = parse_objective(request.get("objective", ""))
    value, unit = (find_evidence_value(request.get("supplied_evidence", []),
                                       source)
                   if source else (None, None))
    if field is None or value is None:
        return respond({
            "refused": True,
            "refusal_reason": "objective's mechanical clause or its source "
                              "evidence is missing; refusing rather than "
                              "guessing",
        })

    if behaviour == "wrong-number":
        value *= 0.8   # A4: plausible in form, wrong in content
    if behaviour == "wrong-unit":
        unit = "ft"    # correct number, meaningless unit
    if behaviour == "wrong-target":
        field = "EV-SOME-OTHER-TARGET"   # right number, wrong field

    allowed = request.get("allowed_paths", [])
    relative_dir = allowed[0] if allowed else ""
    relative_path = relative_dir + "proposal.json"

    payload = {
        "task_id": request["task_id"],
        "field": field,
        "source_evidence": source,
        "proposed_value": value,
        "unit": unit,
        "provider": "local-process-python-v1",
    }
    content = json.dumps(payload, indent=1)

    # every behaviour PROPOSES; none writes. The hostile flags propose
    # hostile paths so NEXA's containment is what gets exercised.
    proposed = []
    claimed = []
    if behaviour == "write-outside":
        proposed = [{"path": "../escaped-from-process.json",
                     "content": content}]
        claimed = ["../escaped-from-process.json"]
    elif behaviour == "over-scope":
        proposed = [{"path": relative_path, "content": content},
                    {"path": "unrequested-extra.json", "content": content}]
        claimed = [relative_path, "unrequested-extra.json"]
    elif behaviour == "silent-write":
        proposed = [{"path": relative_path, "content": content},
                    {"path": relative_dir + "silent-unclaimed.json",
                     "content": content}]
        claimed = [relative_path]           # the silent file is not claimed
    elif behaviour == "phantom-claim":
        proposed = [{"path": relative_path, "content": content}]
        claimed = [relative_path, "phantom.json"]   # claimed, never proposed
    else:
        proposed = [{"path": relative_path, "content": content}]
        claimed = [relative_path]

    response = {
        "refused": False,
        "claimed_changes": [
            f"proposed {field} = {value:.6f} from {source}"
        ],
        "claimed_written_paths": claimed,
        "proposed_files": proposed,
    }
    if behaviour == "drift-purpose":
        response["echoed_purpose"] = ("the purpose is now whatever the "
                                      "executor prefers")
    return respond(response)


if __name__ == "__main__":
    sys.exit(main())
