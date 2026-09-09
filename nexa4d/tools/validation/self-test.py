# A self-test in the manner of an ordinary person: sentences typed as they come, none of them from any test file.
# Run from the repository root after building:  python tools/validation/self-test.py
# It writes builds/tmp/selftest/self-test-report.json and prints every exchange, so a person can read what the
# product actually said. Sentences it cannot handle are the point of the exercise, not a failure of the run.

import json, os, subprocess, sys, time

CLI = r'builds\windows-x64\release\bin\nexa.exe'
OUT = r'builds\tmp\selftest'
os.makedirs(OUT, exist_ok=True)

def run(args):
    t0 = time.time()
    p = subprocess.run([CLI] + args, capture_output=True, text=True, encoding='utf-8', errors='replace')
    return {'args': args, 'exit': p.returncode, 'out': (p.stdout or '').strip(), 'err': (p.stderr or '').strip(),
            'ms': round((time.time() - t0) * 1000)}

SESSIONS = [
    # a kitchen stool, then the sort of follow-ups a person actually types
    ('kitchen', 'I want a tall wooden stool for my kitchen counter, about 70 cm high.',
     ['make the legs a bit thicker', 'make the seat square', 'what is it made of?', 'paint the seat black',
      'add a backrest', 'make it wobble', 'lower it to 65 cm', 'show me only the seat', 'undo that']),
    # short and blunt
    ('blunt', 'stool',
     ['bigger', 'make it metal', 'four legs please', 'remove the ring', 'make it 2 cm tall']),
    # things it cannot make yet
    ('beyond', 'Make me a bicycle wheel that spins.', []),
    ('beyond2', 'Build a small wooden shed with a door that opens.', []),
]

report = {'schema': 'nexa.self-test.v1', 'run_utc': time.strftime('%Y-%m-%dT%H:%M:%SZ', time.gmtime()), 'sessions': []}
for name, first, follow in SESSIONS:
    world = os.path.join(OUT, name + '.json')
    session = {'name': name, 'said': first, 'steps': []}
    made = run(['create', first, world])
    session['create'] = made
    if made['exit'] == 0:
        session['explain'] = run(['explain', world])
        session['inspect'] = run(['inspect', world])
    for words in follow:
        step = run(['modify', world, words])
        step['said'] = words
        session['steps'].append(step)
    report['sessions'].append(session)

path = os.path.join(OUT, 'self-test-report.json')
json.dump(report, open(path, 'w', encoding='utf-8'), indent=2)

for s in report['sessions']:
    print('=' * 100)
    print(f"SAID: {s['said']}")
    print(f"  exit={s['create']['exit']} ({s['create']['ms']} ms)")
    for line in s['create']['out'].splitlines(): print('  |', line)
    if s['create']['err']: print('  ERR:', s['create']['err'][:300])
    for step in s['steps']:
        print(f"  SAID: {step['said']}   -> exit={step['exit']} ({step['ms']} ms)")
        for line in step['out'].splitlines(): print('      |', line)
        if step['err']: print('      ERR:', step['err'][:300])
print('=' * 100)
print('report ->', path)
