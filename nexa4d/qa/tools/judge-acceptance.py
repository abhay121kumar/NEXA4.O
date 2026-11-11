"""The judge of the live acceptance journeys (the owner's item 11 of 2026-11-07: "create one test case script where you will
run nexa live and all the test cases need to pass ... how nexa will respond based on the screenshot, UI and log will
decide that nexa is passed or not").

One journey run of the real application (qa/tools/acceptance-journeys.ps1 starts it) leaves an app log and a folder of
pictures. This reads both and judges every step of the journey against the expectations written in the journey file
(qa/tests/prompts/ACCEPTANCE-JOURNEYS-v1.json) - data, never a sentence or a house in this code.

What the app writes, per step (NexaStudioGameMode.cpp, StepConversation):
  NexaConversation: step i said "S" -> [(refused) ]REPLY            a sentence typed through the command bar
  NexaConversation: step i pressed "@c" -> STATE                     a control pressed (eye=, mode=, inside=, time=, floor=, tags=)
  NexaConversation: step i settled (conversation-i) - STATE; SHOWN  the world and the view at picture conversation-i
  NexaConversation: waiting (waiting-k-nn) T s into the request - stage S "note"; P sketch pieces (a house|parts as glass); card "..."; timeline "..."
  NexaConversationLine: you|NEXA: TEXT                              every line of the conversation as the panel shows it
Step 0 is the request itself; step i (1, 2, ...) is the journey's i-th entry.

Expectation keys (every one optional), per step:
  reply_has [..] / reply_not [..] / reply_any [..]   words of the reply (case-insensitive); for a control, its reply= field
  refused true|false                                  the reply is a refusal
  version N | "same:i" | "more:i"                     the approved design's version after the step
  proposal "open" | "none" | "whole" | "change"       the proposal after the step
  inside "on" | "off"                                 the Inside view
  draft_pieces ">0" | "0"                             pieces of the open draft drawn
  entities ">0" | "0"                                 pieces built in the world
  hash "same:i" | "changed:i"                         the world's content against step i (taking back gives the same hash)
  state_has [..] / state_not [..]                     words of a control's state line
  eye_below CM / eye_above CM                         the camera's eye height after a control
  time T | time_below T | time_above T               the clock after a control
  at_end true                                         the clock stands at the end of the build (any build's length)
  tags ">0"                                           room tags drawn
  picture {"like": i, "unlike": i}                    the 3D view against step i's picture (mean difference of the view's pixels)
Request-level keys (the journey's "request"):
  prompt_shown true                                   the whole request stands in the conversation as typed
  reply_has [..] / reply_not [..]                     the reply to the request (from "Requested:" to the next line of the person)
  sketch_stays_a_house true                           once a sketch was drawn as a house, no later sketch is loose parts
  wait_reply_has [..]                                 the reply to the sentence said while the model works
  waiting_timeline_has [..] / waiting_timeline_not [..]  what the timeline strip reads in every waiting picture
  state like a step (proposal, version, draft_pieces, ...) at picture conversation-0

Run: python.exe -I judge-acceptance.py <journeys.json> <journey id> <app log> <pictures dir> <result.json>
Prints one line per check and ends with PASSED or FAILED; exit 0 only when every check passed.
"""
import json
import re
import struct
import sys
import zlib

sys.stdout.reconfigure(encoding="utf-8")

VIEW = (0.42, 0.15, 0.92, 0.80)   # the part of a picture that is the 3D view in both window sizes (left: the card)
# mean absolute difference (0..255) of the view's pixels, measured 2026-11-07 on the app's own pictures: the same view drawn
# twice 0.2 to 0.3; a roof made flat on a house seen whole 8.9 (a roof is a small part of the view)
LIKE_MAX = 2.0                    # at most this: the same picture
UNLIKE_MIN = 3.0                  # at least this: a different picture


def read_png(path):
    with open(path, "rb") as f:
        data = f.read()
    if data[:8] != b"\x89PNG\r\n\x1a\n":
        raise ValueError("not a PNG")
    pos, idat, width, height, depth, colour = 8, [], 0, 0, 0, 0
    while pos < len(data):
        length = struct.unpack(">I", data[pos:pos + 4])[0]
        kind = data[pos + 4:pos + 8]
        body = data[pos + 8:pos + 8 + length]
        pos += 12 + length
        if kind == b"IHDR":
            width, height, depth, colour = struct.unpack(">IIBB", body[:10])
        elif kind == b"IDAT":
            idat.append(body)
        elif kind == b"IEND":
            break
    if depth != 8 or colour not in (2, 6):
        raise ValueError(f"unsupported PNG: depth {depth}, colour type {colour}")
    bpp = 3 if colour == 2 else 4
    raw = zlib.decompress(b"".join(idat))
    stride = width * bpp
    rows, prev, at = [], bytearray(stride), 0
    for _ in range(height):
        kind = raw[at]
        line = bytearray(raw[at + 1:at + 1 + stride])
        at += 1 + stride
        if kind == 1:
            for i in range(bpp, stride):
                line[i] = (line[i] + line[i - bpp]) & 255
        elif kind == 2:
            for i in range(stride):
                line[i] = (line[i] + prev[i]) & 255
        elif kind == 3:
            for i in range(stride):
                a = line[i - bpp] if i >= bpp else 0
                line[i] = (line[i] + ((a + prev[i]) >> 1)) & 255
        elif kind == 4:
            for i in range(stride):
                a = line[i - bpp] if i >= bpp else 0
                b = prev[i]
                c = prev[i - bpp] if i >= bpp else 0
                p = a + b - c
                pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
                line[i] = (line[i] + (a if pa <= pb and pa <= pc else b if pb <= pc else c)) & 255
        rows.append(bytes(line))
        prev = line
    return width, height, bpp, rows


_views = {}


def view_of(path):
    """The 3D view's pixels, sampled every 4th pixel, as one flat list of (r, g, b); cached per file."""
    if path in _views:
        return _views[path]
    w, h, bpp, rows = read_png(path)
    x0, y0, x1, y1 = int(VIEW[0] * w), int(VIEW[1] * h), int(VIEW[2] * w), int(VIEW[3] * h)
    px = []
    for y in range(y0, y1, 4):
        row = rows[y]
        for x in range(x0, x1, 4):
            px.append((row[x * bpp], row[x * bpp + 1], row[x * bpp + 2]))
    _views[path] = (w, h, px)
    return _views[path]


def difference(a, b):
    wa, ha, pa = view_of(a)
    wb, hb, pb = view_of(b)
    if (wa, ha) != (wb, hb) or not pa:
        return 255.0
    return sum(abs(x[0] - y[0]) + abs(x[1] - y[1]) + abs(x[2] - y[2]) for x, y in zip(pa, pb)) / (3.0 * len(pa))


def spread(path):
    """How much the view varies (0: one flat colour, nothing drawn)."""
    _, _, px = view_of(path)
    if not px:
        return 0.0
    m = [sum(p[k] for p in px) / len(px) for k in range(3)]
    return (sum((p[0] - m[0]) ** 2 + (p[1] - m[1]) ** 2 + (p[2] - m[2]) ** 2 for p in px) / (3.0 * len(px))) ** 0.5


# ---- the log
LINE = re.compile(r"^\[[^\]]*\]\[[^\]]*\]LogTemp: Display: .*? \| (?:Info|Warning|Error) \| \d+ \| [^|]+ \| [^|]+ \| (.*)$")


def read_log(path):
    """Every NEXA log line's message, with the lines that continue it (a reply of several lines) joined by '\n'."""
    out = []
    with open(path, encoding="utf-8", errors="replace") as f:
        for raw in f:
            raw = raw.rstrip("\n").rstrip("\r")
            m = LINE.match(raw)
            if m:
                out.append(m.group(1))
            elif raw.startswith("["):
                out.append("")   # an engine line: ends a continued message
            elif out:
                out[-1] += "\n" + raw
    return out


STEP_SAID = re.compile(r'^NexaConversation: step (\d+) said "(.*)" -> (\(refused\) )?(.*)$', re.S)
STEP_PRESSED = re.compile(r'^NexaConversation: step (\d+) pressed "(.*)" -> (.*)$', re.S)
STEP_SETTLED = re.compile(r'^NexaConversation: step (\d+) settled \(conversation-\d+\) - (.*)$', re.S)
WAITING = re.compile(r'^NexaConversation: waiting \((waiting-[\d-]+)\) (\d+) s into the request - stage (-?\d+) "(.*)"; (\d+) sketch pieces \((a house|parts as glass)\); card "(.*?)"(?:; timeline "(.*)")?$', re.S)
WAIT_SAID = re.compile(r'^NexaConversation: during the wait said "(.*)" -> (\(refused\) )?(.*)$', re.S)


def parse_settled(text):
    s = {"text": text}
    m = re.search(r"admitted, (\d+) entities in the world, hash (\d+)", text)
    if m:
        s["entities"] = int(m.group(1)); s["hash"] = m.group(2)
    m = re.search(r"refused: .*?, hash (\d+)", text)
    if m:
        s["hash"] = m.group(1); s["refused_build"] = True
    m = re.search(r"version (\d+), proposal (#\d+ open \((a whole design|a change)\)|none)", text)
    if m:
        s["version"] = int(m.group(1))
        s["proposal"] = "none" if m.group(2) == "none" else ("whole" if m.group(3) == "a whole design" else "change")
    m = re.search(r"inside (on|off)", text)
    if m:
        s["inside"] = m.group(1)
    m = re.search(r"time ([\d.]+) of ([\d.]+) s", text)
    if m:
        s["time"] = float(m.group(1)); s["duration"] = float(m.group(2))
    m = re.search(r"(\d+) draft pieces \((\d+) glass, (\d+) lifted\)", text)
    if m:
        s["draft_pieces"] = int(m.group(1))
    m = re.search(r"; tags (\d+) \[", text)   # as drawn in the step's picture (2026-11-07)
    if m:
        s["tags"] = int(m.group(1))
    return s


def parse_pressed(text):
    s = {"text": text}
    m = re.search(r"eye=(-?\d+) cm", text)
    if m:
        s["eye"] = int(m.group(1))
    m = re.search(r"inside=(on|off)", text)
    if m:
        s["inside"] = m.group(1)
    m = re.search(r"time=([\d.]+)/([\d.]+)", text)
    if m:
        s["time"] = float(m.group(1)); s["duration"] = float(m.group(2))
    m = re.search(r"tags=(\d+)", text)
    if m:
        s["tags"] = int(m.group(1))
    m = re.search(r'reply="(.*)"$', text, re.S)
    s["reply"] = m.group(1) if m else ""
    return s


def collect(log_lines):
    steps, settled, waits, convo, wait_reply = {}, {}, [], [], None
    for msg in log_lines:
        m = STEP_SAID.match(msg)
        if m:
            steps[int(m.group(1))] = {"kind": "said", "say": m.group(2), "refused": bool(m.group(3)), "reply": m.group(4).replace(" | ", "\n")}
            continue
        m = STEP_PRESSED.match(msg)
        if m:
            p = parse_pressed(m.group(3)); p.update({"kind": "pressed", "say": m.group(2)})
            steps[int(m.group(1))] = p
            continue
        m = STEP_SETTLED.match(msg)
        if m:
            settled[int(m.group(1))] = parse_settled(m.group(2))
            continue
        m = WAITING.match(msg)
        if m:
            waits.append({"name": m.group(1), "seconds": int(m.group(2)), "stage": int(m.group(3)), "note": m.group(4), "sketch": int(m.group(5)), "as": m.group(6), "card": m.group(7),
                          "timeline": m.group(8)})
            continue
        m = WAIT_SAID.match(msg)
        if m:
            wait_reply = {"refused": bool(m.group(2)), "reply": m.group(3).replace(" | ", "\n")}
            continue
        if msg.startswith("NexaConversationLine: "):
            who, _, text = msg[len("NexaConversationLine: "):].partition(": ")
            convo.append((who, text))
    return steps, settled, waits, convo, wait_reply


# ---- the checks
class Judge:
    def __init__(self):
        self.rows = []

    def check(self, where, what, ok, detail):
        self.rows.append({"where": where, "what": what, "pass": bool(ok), "detail": detail})
        print(f"{'PASS' if ok else 'FAIL'} | {where} | {what} | {detail}")


def lower(s):
    return (s or "").lower()


def count_ok(spec, value):
    if value is None:
        return False
    spec = str(spec)
    if spec.startswith(">"):
        return value > float(spec[1:])
    if spec.startswith("<"):
        return value < float(spec[1:])
    return value == float(spec)


def judge_state(J, where, exp, state, settled_all):
    def rel(spec, key):
        kind, _, ref = str(spec).partition(":")
        other = settled_all.get(int(ref), {}) if ref else {}
        return kind, other.get(key)

    if "version" in exp:
        v = state.get("version")
        spec = exp["version"]
        if isinstance(spec, int):
            J.check(where, f"version {spec}", v == spec, f"version {v}")
        else:
            kind, other = rel(spec, "version")
            ok = (v == other) if kind == "same" else (v is not None and other is not None and v > other)
            J.check(where, f"version {spec}", ok, f"version {v} (step {spec.split(':')[1]}: {other})")
    if "proposal" in exp:
        p = state.get("proposal")
        want = exp["proposal"]
        ok = (p in ("whole", "change")) if want == "open" else (p == want)
        J.check(where, f"proposal {want}", ok, f"proposal {p}")
    for key in ("inside",):
        if key in exp:
            J.check(where, f"{key} {exp[key]}", state.get(key) == exp[key], f"{key} {state.get(key)}")
    for key in ("draft_pieces", "entities", "tags"):
        if key in exp:
            spec = exp[key]
            if isinstance(spec, str) and (spec.startswith("same:") or spec.startswith("changed:")):
                # against another step's count (2026-11-08: a change on a side the camera does not see changes the draft's
                # pieces, not the picture)
                kind, other = rel(spec, key)
                v = state.get(key)
                ok = (v == other) if kind == "same" else (v is not None and other is not None and v != other)
                J.check(where, f"{key} {spec}", ok, f"{key} {v} (step {spec.split(':')[1]}: {other})")
            else:
                J.check(where, f"{key} {spec}", count_ok(spec, state.get(key)), f"{key} {state.get(key)}")
    if "hash" in exp:
        kind, other = rel(exp["hash"], "hash")
        h = state.get("hash")
        ok = (h == other) if kind == "same" else (h is not None and other is not None and h != other)
        J.check(where, f"hash {exp['hash']}", ok, f"hash {h} (step {exp['hash'].split(':')[1]}: {other})")


def judge_reply(J, where, exp, reply, refused):
    r = lower(reply)
    for w in exp.get("reply_has", []):
        J.check(where, f'says "{w}"', lower(w) in r, reply[:240].replace("\n", " / "))
    for w in exp.get("reply_not", []):
        J.check(where, f'does not say "{w}"', lower(w) not in r, reply[:240].replace("\n", " / "))
    if exp.get("reply_any"):
        J.check(where, f"says one of {exp['reply_any']}", any(lower(w) in r for w in exp["reply_any"]), reply[:240].replace("\n", " / "))
    if "refused" in exp:
        J.check(where, f"refused {exp['refused']}", refused == exp["refused"], f"refused {refused}")


def picture_of(pics, i):
    import os
    p = os.path.join(pics, f"conversation-{i}.png")
    return p if os.path.exists(p) else None


def main():
    spec_file, journey_id, log_file, pics, out_file = sys.argv[1:6]
    # "live" or "kept" (acceptance-journeys.ps1): a kept answer comes at once, so a run of it has no wait to judge - its
    # wait checks are said as skipped, never counted (2026-11-07 20:27: the kept run of the owner's brief failed three
    # wait checks that cannot apply to it)
    run_kind = sys.argv[6] if len(sys.argv) > 6 else "live"
    spec = json.load(open(spec_file, encoding="utf-8"))
    journey = next(j for j in spec["journeys"] if j["id"] == journey_id)
    steps, settled, waits, convo, wait_reply = collect(read_log(log_file))
    J = Judge()
    waited = run_kind == "live"

    # ---- the request
    req = journey.get("request", {})
    where = "request"
    prompt = journey.get("prompt", "")
    if req.get("prompt_shown") and prompt:
        shown = [t for who, t in convo if who == "you"]
        J.check(where, "the whole request stands in the conversation as typed", any(t.strip() == prompt.strip() for t in shown), shown[0][:160] if shown else "no line of the person")
    # the reply to the request: the NEXA lines after the request's own line, up to the person's next sentence - leaving out
    # the sentence said while NEXA worked and its answer ("Still working on ..."), which are not the request's reply
    # (2026-11-07 20:01: the request was judged on the wait's answer)
    first_reply = ""
    wait_say = (journey.get("wait_say") or "").strip()
    yous = [t.strip() for who, t in convo if who == "you"]
    # a journey with a typed request is judged on that request's reply only: when the line is not there, nothing is (another
    # sentence's reply would pass words it merely quotes)
    request_line = prompt.strip() if prompt.strip() in yous else (None if prompt.strip() else (yous[0] if yous else None))
    seen_request, skip_answer = False, False
    for who, t in convo:
        if not seen_request:
            seen_request = who == "you" and t.strip() == request_line
            continue
        if who == "you" and wait_say and t.strip() == wait_say and not first_reply:
            skip_answer = True; continue
        if who == "you":
            break
        if skip_answer:
            skip_answer = False; continue
        first_reply += t + "\n"
    # the proposal's own reply (the acknowledgement) is written when the run settles: the NEXA lines before step 1's sentence
    if req:
        judge_reply(J, where, req, first_reply, False)
    wait_keys = ("sketch_stays_a_house", "wait_reply_has", "waiting_card_not", "waiting_timeline_has", "waiting_timeline_not")
    if not waited and any(req.get(k) for k in wait_keys):
        print(f"SKIP | {where} | the checks of the wait ({', '.join(k for k in wait_keys if req.get(k))}) | a kept answer: there was no wait")
        req = {k: v for k, v in req.items() if k not in wait_keys}
    if req.get("sketch_stays_a_house"):
        became_house, later_parts = False, []
        for w in waits:
            if w["as"] == "a house" and w["sketch"] > 0:
                became_house = True
            elif became_house and w["sketch"] > 0:
                later_parts.append(f"{w['name']} at {w['seconds']} s ({w['sketch']} pieces)")
        J.check(where, "once the sketch was a house it stays a house", became_house and not later_parts, ("never a house" if not became_house else ("; ".join(later_parts) or "stayed a house")))
    if req.get("wait_reply_has"):
        J.check(where, "a question while NEXA works is answered", wait_reply is not None and not wait_reply["refused"] and all(lower(w) in lower(wait_reply["reply"]) for w in req["wait_reply_has"]),
                (wait_reply or {}).get("reply", "nothing said during the wait")[:200].replace("\n", " / "))
    if req.get("waiting_card_not"):
        bad = [f"{w['name']}: {w['card']}" for w in waits if any(lower(x) in lower(w["card"]) for x in req["waiting_card_not"])]
        J.check(where, f"while NEXA works the card never says {req['waiting_card_not']}", not bad, "; ".join(bad[:3]) or f"{len(waits)} waiting pictures")
    if req.get("waiting_timeline_has") or req.get("waiting_timeline_not"):
        read = [w for w in waits if w.get("timeline") is not None]
        bad = [f"{w['name']}: {w['timeline']}" for w in read
               if not all(lower(x) in lower(w["timeline"]) for x in req.get("waiting_timeline_has", []))
               or any(lower(x) in lower(w["timeline"]) for x in req.get("waiting_timeline_not", []))]
        J.check(where, f"while NEXA works the timeline says {req.get('waiting_timeline_has', [])} and never {req.get('waiting_timeline_not', [])}",
                read and not bad, "; ".join(bad[:3]) or (f"{len(read)} waiting pictures, e.g. {read[0]['timeline']}" if read else "no waiting picture with the timeline's words"))
    if 0 in settled:
        judge_state(J, where, req, settled[0], settled)
    elif any(k in req for k in ("version", "proposal", "draft_pieces", "entities")):
        J.check(where, "the request settled", False, "no settled line for step 0")
    if picture_of(pics, 0):
        sp = spread(picture_of(pics, 0))
        J.check(where, "something is drawn in the 3D view", sp > 8.0, f"spread {sp:.1f}")

    # ---- every step
    for i, st in enumerate(journey.get("steps", []), start=1):
        where = f"step {i} \"{st['do']}\""
        exp = st.get("expect", {})
        got = steps.get(i)
        if got is None:
            J.check(where, "the step ran", False, "no log line for it")
            continue
        if got["kind"] == "said":
            judge_reply(J, where, exp, got["reply"], got["refused"])
        else:
            judge_reply(J, where, exp, got.get("reply", ""), False)
            for w in exp.get("state_has", []):
                J.check(where, f'state shows "{w}"', lower(w) in lower(got["text"]), got["text"][:200])
            for w in exp.get("state_not", []):
                J.check(where, f'state does not show "{w}"', lower(w) not in lower(got["text"]), got["text"][:200])
            if "eye_below" in exp:
                J.check(where, f"eye below {exp['eye_below']} cm", got.get("eye") is not None and got["eye"] < exp["eye_below"], f"eye {got.get('eye')} cm")
            if "eye_above" in exp:
                J.check(where, f"eye above {exp['eye_above']} cm", got.get("eye") is not None and got["eye"] > exp["eye_above"], f"eye {got.get('eye')} cm")
            for key, op in (("time", "=="), ("time_below", "<"), ("time_above", ">")):
                if key in exp:
                    t = got.get("time")
                    ok = t is not None and (abs(t - exp[key]) < 0.05 if op == "==" else (t < exp[key] if op == "<" else t > exp[key]))
                    J.check(where, f"time {op} {exp[key]}", ok, f"time {t} of {got.get('duration')}")
            if exp.get("at_end"):
                t, d = got.get("time"), got.get("duration")
                J.check(where, "the clock stands at the end of the build", t is not None and d is not None and d > 0 and t >= d - 0.05, f"time {t} of {d}")
            if "tags" in exp:
                # the tags drawn in the step's picture (its settled line) - a control's own line is read before the next paint
                # and carries the view before's (2026-11-07 20:01: "tags=3" where the picture shows none)
                drawn = settled.get(i, {})
                n = drawn.get("tags", got.get("tags"))
                J.check(where, f"tags {exp['tags']}", count_ok(exp["tags"], n), f"tags {n}" + (" as drawn in the picture" if "tags" in drawn else " (read before the view was drawn)"))
        state = settled.get(i)
        if state is None and any(k in exp for k in ("version", "proposal", "inside", "draft_pieces", "entities", "hash")):
            J.check(where, "the step settled", False, "no settled line")
        elif state is not None:
            judge_state(J, where, {k: v for k, v in exp.items() if k != "tags"}, state, settled)
        pic = exp.get("picture")
        if pic:
            me = picture_of(pics, i)
            for rel, i2 in pic.items():
                other = picture_of(pics, i2)
                if not me or not other:
                    J.check(where, f"picture {rel} step {i2}", False, f"picture missing ({me}, {other})")
                    continue
                d = difference(me, other)
                ok = d <= LIKE_MAX if rel == "like" else d >= UNLIKE_MIN
                J.check(where, f"the view is {'the same as' if rel == 'like' else 'different from'} step {i2}'s", ok, f"mean difference {d:.1f} of 255")

    passed = all(r["pass"] for r in J.rows)
    json.dump({"journey": journey_id, "log": log_file, "pictures": pics, "passed": passed,
               "checks": len(J.rows), "failed": sum(1 for r in J.rows if not r["pass"]), "rows": J.rows},
              open(out_file, "w", encoding="utf-8"), indent=1, ensure_ascii=False)
    print(("PASSED" if passed else "FAILED") + f": {journey_id}, {len(J.rows)} checks, {sum(1 for r in J.rows if not r['pass'])} failed")
    return 0 if passed else 1


if __name__ == "__main__":
    sys.exit(main())
