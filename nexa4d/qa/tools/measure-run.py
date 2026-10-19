#!/usr/bin/env python3
"""N10 step 1 (N10-ENGINEERING-PLAN-2026-10-19.md): measure a Studio run from its own log and transcripts, against the
frozen speed targets. Nothing here is typed in: every figure is read from what the run wrote.

  python qa/tools/measure-run.py <app log> [--runs <logs/runs/<stamp>>] [--out <dir>] [--label cold|warm] [--targets <json>]

Reads
  the app log       logs/app/run-nexa-app-<stamp>.log (UTF-8 or UTF-16): NexaPrompt, NexaAck, NexaConversationLine,
                    NexaPreview, NexaBuild, NexaWorld, NexaChange, NexaSelect, NexaRuntime fps=, NexaSteps, the model
                    runtime's "ready after", "Pass ... answered", "Answer from cache"
  the run folder    nexa-run.txt and transcripts/NNN-request.json, NNN-response.json, cached-NNN.json
Writes
  <out>/measure.json and <out>/MEASURE.md: one row per target with the measured figure and reached / not reached /
  not measured, plus the model-call table (prompt tokens and ms, answer tokens and ms, cached, error).
The frozen targets file is checked against its recorded SHA256; a changed file is reported and not judged.
"""
import argparse, glob, hashlib, json, os, re, sys
from datetime import datetime

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(HERE, '..', '..'))
DEFAULT_TARGETS = os.path.join(REPO, 'qa', 'tests', 'prompts', 'ACCEPTANCE-SPEED-TARGETS-v1.json')


def read_text(path):
    b = open(path, 'rb').read()
    if b[:2] == b'\xff\xfe':
        return b.decode('utf-16-le', errors='replace')
    return b.decode('utf-8-sig', errors='replace')


UE_STAMP = re.compile(r'^\[(\d{4})\.(\d\d)\.(\d\d)-(\d\d)\.(\d\d)\.(\d\d):(\d{3})\]')
NEXA_STAMP = re.compile(r'(\d\d)-(\d\d)-(\d{4}) (\d\d):(\d\d):(\d\d) \|')


def stamp_of(line):
    """Seconds (float) of a log line: the engine's millisecond stamp when present, else NEXA's own second stamp."""
    m = UE_STAMP.match(line)
    if m:
        y, mo, d, h, mi, s, ms = (int(x) for x in m.groups())
        return datetime(y, mo, d, h, mi, s, ms * 1000).timestamp()
    m = NEXA_STAMP.search(line)
    if m:
        d, mo, y, h, mi, s = (int(x) for x in m.groups())
        return datetime(y, mo, d, h, mi, s).timestamp()
    return None


def first(lines, pattern):
    rx = re.compile(pattern)
    for l in lines:
        if rx.search(l):
            return l
    return None


def all_matching(lines, pattern):
    rx = re.compile(pattern)
    return [l for l in lines if rx.search(l)]


def num(pattern, line, cast=float):
    m = re.search(pattern, line or '')
    return cast(m.group(1)) if m else None


def verify_targets(path):
    sha = path + '.sha256'
    if not os.path.exists(sha):
        return False, 'no recorded hash'
    recorded = open(sha, encoding='utf-8').read().split()[0].lower()
    actual = hashlib.sha256(open(path, 'rb').read()).hexdigest()
    return recorded == actual, ('hash verified: ' + actual[:12] + '...') if recorded == actual else 'HASH MISMATCH: the targets differ from the frozen ones'


def model_calls(run_dir):
    """One row per model call from the transcripts, plus the cached notes."""
    rows = []
    if not run_dir:
        return rows
    for rq in sorted(glob.glob(os.path.join(run_dir, 'transcripts', '*-request.json'))):
        n = os.path.basename(rq)[:3]
        rs = rq.replace('-request.json', '-response.json')
        row = {'call': int(n), 'cached': False}
        try:
            req = json.load(open(rq, encoding='utf-8', errors='replace'))
            body = req.get('body') or {}
            if isinstance(body, str):
                body = json.loads(body)
            row['max_tokens'] = body.get('max_tokens')
            row['prompt_chars'] = sum(len(m.get('content', '')) for m in body.get('messages', []))
            row['cache_prompt'] = body.get('cache_prompt')
        except Exception as e:  # noqa: BLE001
            row['error'] = 'request unreadable: %s' % e
        try:
            res = json.load(open(rs, encoding='utf-8', errors='replace'))
            row['seconds'] = round(res.get('seconds', 0.0), 1)
            row['http'] = res.get('http_status')
            if res.get('error'):
                row['error'] = res['error']
            raw = res.get('raw')
            raw = json.loads(raw) if isinstance(raw, str) and raw else (raw or {})
            t = raw.get('timings', {}) if isinstance(raw, dict) else {}
            row['prompt_tokens'] = t.get('prompt_n'); row['prompt_ms'] = t.get('prompt_ms') and round(t['prompt_ms'])
            row['answer_tokens'] = t.get('predicted_n'); row['answer_ms'] = t.get('predicted_ms') and round(t['predicted_ms'])
            row['tokens_per_s'] = t.get('predicted_per_second') and round(t['predicted_per_second'], 2)
            if isinstance(raw, dict) and raw.get('choices'):
                row['finish'] = raw['choices'][0].get('finish_reason')
        except Exception as e:  # noqa: BLE001
            row.setdefault('error', 'response unreadable: %s' % e)
        rows.append(row)
    for c in sorted(glob.glob(os.path.join(run_dir, 'transcripts', 'cached-*.json'))):
        try:
            j = json.load(open(c, encoding='utf-8', errors='replace'))
            rows.append({'call': 'cached-%03d' % j.get('hit', 0), 'cached': True, 'seconds': 0.0, 'answer_tokens_then': j.get('tokens_then'), 'seconds_then': j.get('seconds_then'), 'key': j.get('key')})
        except Exception as e:  # noqa: BLE001
            rows.append({'call': os.path.basename(c), 'cached': True, 'error': str(e)})
    return rows


def measure(app_log, run_dir, label):
    lines = read_text(app_log).splitlines()
    out = {'app_log': app_log, 'run_dir': run_dir, 'label': label, 'measured_utc': datetime.now().strftime('%Y-%m-%dT%H:%M:%S'), 'figures': {}, 'notes': []}
    f = out['figures']
    prompt_line = first(lines, r'NexaPrompt: ')
    t_prompt = stamp_of(prompt_line) if prompt_line else None
    # acknowledgement: the NexaAck line of the prompt sentence (the first NexaAck after the prompt)
    acks = [l for l in all_matching(lines, r'NexaAck: ') if t_prompt is None or (stamp_of(l) or 0) >= t_prompt - 1]
    f['ack_ms'] = num(r'NexaAck: ([\d.]+) ms', acks[0]) if acks else None
    if not acks:
        out['notes'].append('no NexaAck line: the run predates the stopwatch (not measured, now instrumented)')
    ready = first(lines, r'model runtime is ready after ([\d.]+) s')
    f['runtime_ready_s'] = num(r'ready after ([\d.]+) s', ready) if ready else None
    f['runtime_started'] = 1 if first(lines, r'Starting the model runtime') else 0
    outline = first(lines, r'Progress \[outline\]|OutlineReady|parts in \d+ systems')
    f['outline_s'] = round(stamp_of(outline) - t_prompt, 1) if outline and t_prompt and stamp_of(outline) else None
    picture = first(lines, r'NexaPreview: drawing what is understood so far|NexaPreview: \d+ planned entities')
    f['first_picture_s'] = round(stamp_of(picture) - t_prompt, 1) if picture and t_prompt and stamp_of(picture) else None
    built = first(lines, r'NexaWorld: hash \d+, \d+ pieces, revision 1 of 1, after the build')
    f['built_s'] = round(stamp_of(built) - t_prompt, 1) if built and t_prompt and stamp_of(built) else None
    if label == 'cold':
        f['built_cold_s'] = f['built_s']   # the cold target is judged against the owner's run; the warm target against 30 s
    if f['first_picture_s'] is None and f.get('built_s') is not None:
        f['first_picture_s'] = f['built_s']   # no coarse preview was drawn before the home itself stood: the built home is the first picture
    changes = all_matching(lines, r'NexaChange: ([\d.]+) ms from the sentence')
    f['change_ms'] = max(num(r'NexaChange: ([\d.]+) ms', l) for l in changes) if changes else None
    if not changes and first(lines, r'NexaChange: applied as a difference'):
        out['notes'].append('a change was applied but the run predates the change stopwatch (not measured, now instrumented)')
    selects = all_matching(lines, r'NexaSelect: ([\d.]+) ms')
    f['select_ms'] = max(num(r'NexaSelect: ([\d.]+) ms', l) for l in selects) if selects else None
    # frame rate: the runtime diagnostics' fps samples, split by working=1 / working=0
    fps_w, fps_i = [], []
    for l in all_matching(lines, r'NexaRuntime: .*fps=(\d+)'):
        v = num(r'fps=(\d+)', l, int); w = num(r'working=(\d)', l, int)
        (fps_w if w == 1 else fps_i).append(v)
    f['fps_working'] = min(fps_w) if fps_w else None
    mm = [num(r'model_mem=(\d+) MB', l, int) for l in all_matching(lines, r'NexaRuntime: .*model_mem=(\d+) MB')]
    f['model_mem_mb_max'] = max(mm) if mm else None   # the model runtime's working set at its largest (0 while asleep)
    fr = [num(r'free=(\d+) MB', l, int) for l in all_matching(lines, r'NexaRuntime: .*free=(\d+) MB')]
    f['free_mb_min'] = min(fr) if fr else None
    f['fps_working_samples'] = len(fps_w)
    f['fps_idle'] = min(fps_i) if fps_i else None
    f['fps_idle_samples'] = len(fps_i)
    f['answers_from_cache'] = len([l for l in lines if 'Answer from cache' in l])
    passes = all_matching(lines, r'Pass \w+ : the model answered in')
    f['model_calls_logged'] = len(passes)
    f['model_seconds_logged'] = round(sum(num(r'answered in ([\d.]+) s', l) or 0 for l in passes), 1)
    out['calls'] = model_calls(run_dir)
    if out['calls']:
        real = [c for c in out['calls'] if not c.get('cached')]
        f['model_calls'] = len(real)
        f['model_seconds'] = round(sum(c.get('seconds') or 0 for c in real), 1)
        f['prompt_tokens'] = sum(c.get('prompt_tokens') or 0 for c in real)
        f['prompt_ms'] = sum(c.get('prompt_ms') or 0 for c in real)
        f['answer_tokens'] = sum(c.get('answer_tokens') or 0 for c in real)
        f['answer_ms'] = sum(c.get('answer_ms') or 0 for c in real)
        f['failed_calls'] = len([c for c in real if c.get('http') != 200])
        f['cached_calls'] = len([c for c in out['calls'] if c.get('cached')])
    return out


def judge(measured, targets):
    rows = []
    label = measured.get('label') or ''
    for t in targets['targets']:
        v = measured['figures'].get(t['id'])
        applies = t.get('applies', '')
        relevant = (label == '' or label in applies or 'cold and warm' in applies or applies.startswith(label))
        if v is None:
            status = 'not measured'
        elif t.get('at_least'):
            status = 'reached' if v >= t['limit'] else 'not reached'
        else:
            status = 'reached' if v <= t['limit'] else 'not reached'
        rows.append({'id': t['id'], 'what': t['what'], 'limit': t['limit'], 'unit': t['unit'], 'at_least': bool(t.get('at_least')), 'applies': applies,
                     'measured': v, 'status': status if relevant else status + ' (does not apply to a %s run)' % label})
    return rows


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('app_log')
    ap.add_argument('--runs', default='', help='the run folder (logs/runs/<stamp>) with nexa-run.txt and transcripts')
    ap.add_argument('--out', default='', help='where measure.json and MEASURE.md go (default: beside the run folder, else third_party/ai_agent_debugging/evidence/n10)')
    ap.add_argument('--label', default='', help='cold or warm')
    ap.add_argument('--targets', default=DEFAULT_TARGETS)
    a = ap.parse_args()
    ok, note = verify_targets(a.targets)
    targets = json.load(open(a.targets, encoding='utf-8'))
    measured = measure(a.app_log, a.runs, a.label)
    rows = judge(measured, targets) if ok else []
    out_dir = a.out or os.path.join(REPO, 'third_party', 'ai_agent_debugging', 'evidence', 'n10', 'measure-' + (a.label + '-' if a.label else '') + datetime.now().strftime('%Y%m%d-%H%M%S'))
    os.makedirs(out_dir, exist_ok=True)
    json.dump({'targets_file': a.targets, 'targets_hash': note, 'measured': measured, 'judged': rows}, open(os.path.join(out_dir, 'measure.json'), 'w', encoding='utf-8'), indent=1)
    md = ['# Measured run: %s (%s)' % (os.path.basename(a.app_log), a.label or 'unlabelled'), '', 'Targets: `%s` [%s].' % (os.path.relpath(a.targets, REPO).replace(os.sep, '/'), note), '']
    if not ok:
        md.append('**The targets file did not verify; nothing was judged.**')
    else:
        md += ['| target | limit | measured | status |', '|---|---|---|---|']
        for r in rows:
            lim = ('>= ' if r['at_least'] else '<= ') + str(r['limit']) + ' ' + r['unit']
            md.append('| %s | %s | %s | %s |' % (r['what'], lim, '-' if r['measured'] is None else r['measured'], r['status']))
    f = measured['figures']
    md += ['', '## The run in numbers', '']
    for k in ('runtime_ready_s', 'runtime_started', 'answers_from_cache', 'model_calls', 'model_seconds', 'prompt_tokens', 'prompt_ms', 'answer_tokens', 'answer_ms', 'failed_calls', 'cached_calls', 'fps_working_samples', 'fps_idle_samples'):
        if k in f:
            md.append('- %s: %s' % (k, f[k]))
    for n in measured['notes']:
        md.append('- note: ' + n)
    if measured['calls']:
        md += ['', '## Model calls', '', '| call | prompt tokens | prompt ms | answer tokens | answer ms | tokens/s | seconds | http | cached | error |', '|---|---|---|---|---|---|---|---|---|---|']
        for c in measured['calls']:
            md.append('| %s | %s | %s | %s | %s | %s | %s | %s | %s | %s |' % (c.get('call'), c.get('prompt_tokens', ''), c.get('prompt_ms', ''), c.get('answer_tokens', c.get('answer_tokens_then', '')), c.get('answer_ms', ''), c.get('tokens_per_s', ''), c.get('seconds', ''), c.get('http', ''), 'yes' if c.get('cached') else '', c.get('error', '')))
    open(os.path.join(out_dir, 'MEASURE.md'), 'w', encoding='utf-8').write('\n'.join(md) + '\n')
    print('\n'.join(md))
    print('\n-> ' + out_dir)
    return 0


if __name__ == '__main__':
    sys.exit(main())
