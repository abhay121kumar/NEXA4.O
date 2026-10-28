#!/usr/bin/env python3
"""The six measures of the first minute, read from the outcome ledgers the application writes (the owner's gap 5,
2026-10-28; plan docs/roadmap/NEXA-OUTCOME-CONTRACT-CHECKPOINT-PLAN-2026-10-28.md, section 3c). Nothing here is typed
in: every figure comes from logs/outcomes/outcomes-*.jsonl (one JSON line per sentence, written by the Studio and by
`nexa converse`) and, for the cold start, from the application logs' own "model runtime is ready after N s" line.

    python qa/tools/measure-outcomes.py [--logs <dir>] [--label studio|cli|all] [--out <dir>] [--since YYYYMMDD]

Writes <out>/MEASURES.md and <out>/measures.json: the six measures with the number of sessions and sentences they
came from, and the per-session rows. A measure no session could give is "not measured", never a number.
"""
import argparse, glob, json, os, re, statistics, sys
from datetime import datetime

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(HERE, '..', '..'))


def read_text(path):
    b = open(path, 'rb').read()
    return b.decode('utf-16-le', errors='replace') if b[:2] == b'\xff\xfe' else b.decode('utf-8-sig', errors='replace')


def session_of(path):
    """One ledger file = one session: its contracts, in order."""
    rows = []
    for line in read_text(path).splitlines():
        line = line.strip()
        if not line:
            continue
        try:
            rows.append(json.loads(line))
        except json.JSONDecodeError:
            pass
    return rows


def measures_of(rows):
    """The six measures of one session, from its contracts alone."""
    builds = [r for r in rows if r.get('result') == 'built']
    changes = [r for r in rows if r.get('result') in ('changed', 'rebuilt', 'refused', 'not applied')]
    applied = [r for r in rows if r.get('result') in ('changed', 'rebuilt')]
    checked = [r for r in rows if r.get('result') == 'changed' and r.get('preservation_checked')]
    preserved = [r for r in checked if r.get('preserved_all')]
    failures = [r for r in rows if r.get('result') == 'not applied' or (r.get('result') == 'changed' and r.get('preservation_checked') and not r.get('preserved_all'))]
    recovered = [r for r in failures if r.get('result') == 'not applied' and r.get('restored')]
    first_useful = next((r.get('seconds') for r in rows if r.get('result') in ('built', 'changed', 'rebuilt') and (r.get('pieces_after') or 0) > 0), None)
    first_verified = next((r.get('seconds') for r in rows if r.get('result') == 'changed' and r.get('intent_verified')), None)
    rate = lambda a, b: (len(a) / len(b)) if b else None
    return {'sentences': len(rows), 'builds': len(builds), 'time_to_first_useful_response_s': first_useful, 'time_to_first_verified_change_s': first_verified,
            'changes_attempted': len(changes), 'changes_applied': len(applied), 'edit_success_rate': rate(applied, changes),
            'preservation_checks': len(checked), 'preserved': len(preserved), 'preservation_rate': rate(preserved, checked),
            'failures': len(failures), 'recovered': len(recovered), 'recovery_rate': rate(recovered, failures)}


def cold_starts(app_logs):
    """The model runtime's own ready time, from every application log that started it."""
    out = []
    for path in app_logs:
        try:
            for m in re.finditer(r'model runtime is ready after ([\d.]+) s', read_text(path)):
                out.append((os.path.basename(path), float(m.group(1))))
        except OSError:
            pass
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--logs', default=os.path.join(REPO, 'logs'), help='the logs root (default <repo>/logs)')
    ap.add_argument('--label', default='all', help='studio, cli, test, or all')
    ap.add_argument('--out', default='', help='where MEASURES.md and measures.json go (default third_party/ai_agent_debugging/evidence/outcomes/measures-<stamp>)')
    ap.add_argument('--since', default='', help='only ledgers stamped on or after this day (YYYYMMDD)')
    a = ap.parse_args()
    files = sorted(glob.glob(os.path.join(a.logs, 'outcomes', 'outcomes-*.jsonl')))
    if a.label != 'all':
        files = [f for f in files if os.path.basename(f).startswith('outcomes-' + a.label + '-')]
    if a.since:
        files = [f for f in files if re.search(r'-(\d{8})-\d{6}\.jsonl$', f) and re.search(r'-(\d{8})-\d{6}\.jsonl$', f).group(1) >= a.since]
    sessions = []
    for f in files:
        rows = session_of(f)
        if not rows:
            continue
        m = measures_of(rows)
        m['file'] = os.path.relpath(f, REPO).replace(os.sep, '/')
        m['label'] = os.path.basename(f).split('-')[1]
        sessions.append(m)
    cold = cold_starts(sorted(glob.glob(os.path.join(a.logs, 'app', '*.log'))) + sorted(glob.glob(os.path.join(REPO, 'third_party', 'ai_agent_debugging', 'logs', 'app', '*.log'))))

    def pooled(key, what):
        vals = [s[key] for s in sessions if s.get(key) is not None]
        if not vals:
            return {'value': None, 'sessions': 0, 'note': 'not measured: no session gave it'}
        return {'value': (statistics.median(vals) if what == 'median' else sum(vals) / len(vals)), 'sessions': len(vals), 'min': min(vals), 'max': max(vals), 'how': what + ' over sessions'}

    def pooled_rate(num, den):
        n = sum(s[num] for s in sessions); d = sum(s[den] for s in sessions)
        return {'value': (n / d) if d else None, 'numerator': n, 'denominator': d, 'sessions': len([s for s in sessions if s[den]]), 'note': None if d else 'not measured: nothing to count'}

    summary = {
        'schema': 'nexa.outcome-measures-summary.v1', 'measured_utc': datetime.now().strftime('%Y-%m-%dT%H:%M:%S'), 'sessions': len(sessions), 'sentences': sum(s['sentences'] for s in sessions),
        'measured_on': 'this machine, from the application\'s own ledgers and logs; no target is typed in',
        'time_to_first_useful_response_s': pooled('time_to_first_useful_response_s', 'median'),
        'time_to_first_verified_change_s': pooled('time_to_first_verified_change_s', 'median'),
        'edit_success_rate': pooled_rate('changes_applied', 'changes_attempted'),
        'preservation_rate': pooled_rate('preserved', 'preservation_checks'),
        'recovery_rate': pooled_rate('recovered', 'failures'),
        'cold_start_s': ({'value': statistics.median([c[1] for c in cold]), 'runs': len(cold), 'min': min(c[1] for c in cold), 'max': max(c[1] for c in cold), 'how': 'median of the model runtime\'s own ready time over the application logs'}
                         if cold else {'value': None, 'runs': 0, 'note': 'not measured: no application log on this machine started the model runtime'}),
    }
    out_dir = a.out or os.path.join(REPO, 'third_party', 'ai_agent_debugging', 'evidence', 'outcomes', 'measures-' + datetime.now().strftime('%Y%m%d-%H%M%S'))
    os.makedirs(out_dir, exist_ok=True)
    json.dump({'summary': summary, 'sessions': sessions, 'cold_starts': cold}, open(os.path.join(out_dir, 'measures.json'), 'w', encoding='utf-8'), indent=1)

    def show(m):
        v = m.get('value')
        if v is None:
            return '-'
        return ('%.2f' % v) if isinstance(v, float) else str(v)
    md = ['# The six measures of the first minute (%s)' % summary['measured_utc'], '',
          'Read from %d session ledger(s), %d sentences, under `%s`. %s.' % (summary['sessions'], summary['sentences'], os.path.relpath(os.path.join(a.logs, 'outcomes'), REPO).replace(os.sep, '/'), summary['measured_on']), '',
          '| measure | value | from | note |', '|---|---|---|---|']
    for key, what in (('time_to_first_useful_response_s', 'time to first useful response (s)'), ('time_to_first_verified_change_s', 'time to first verified change (s)'),
                      ('edit_success_rate', 'edit success rate'), ('preservation_rate', 'preservation rate'), ('recovery_rate', 'recovery rate'), ('cold_start_s', 'cold-start time (s)')):
        m = summary[key]
        frm = ('%d sessions' % m['sessions']) if 'sessions' in m else ('%d runs' % m.get('runs', 0))
        if 'numerator' in m:
            frm = '%d of %d' % (m['numerator'], m['denominator'])
        md.append('| %s | %s | %s | %s |' % (what, show(m), frm, m.get('note') or m.get('how') or ''))
    md += ['', '## Sessions', '', '| ledger | label | sentences | builds | first useful (s) | first verified (s) | edits applied/attempted | preserved/checked | recovered/failures |', '|---|---|---|---|---|---|---|---|---|']
    for s in sessions:
        f = lambda v: '-' if v is None else ('%.2f' % v if isinstance(v, float) else str(v))
        md.append('| %s | %s | %d | %d | %s | %s | %d/%d | %d/%d | %d/%d |' % (s['file'], s['label'], s['sentences'], s['builds'], f(s['time_to_first_useful_response_s']), f(s['time_to_first_verified_change_s']),
                                                                               s['changes_applied'], s['changes_attempted'], s['preserved'], s['preservation_checks'], s['recovered'], s['failures']))
    open(os.path.join(out_dir, 'MEASURES.md'), 'w', encoding='utf-8').write('\n'.join(md) + '\n')
    print('\n'.join(md))
    print('\n-> ' + out_dir)
    return 0


if __name__ == '__main__':
    sys.exit(main())
