# Choose the lighting rig by measurement, not by eye. Each row runs the whole product loop in the application (a
# sentence makes a wooden stool, a second paints its seat black) and judges the frame. The chosen numbers are baked
# into NexaStudioGameMode as defaults; see docs/results/PHASE3-SURFACE-AND-LIGHT-2026-09-07.md.
# Usage: python tools/validation/measure-lighting.py

import json, os, subprocess, sys, time
UE = r'E:\dekstop application\software\UE_5.8\Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
PROJ = r'D:\personal project\NEXA-4\nexa4d\apps\studio\NexaStudio.uproject'
ROOT = r'D:\personal project\NEXA-4\nexa4d'
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from importlib import import_module
read_png = import_module('measure-frame'.replace('-', '_')) if False else None
exec(open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'measure-frame.py'), encoding='utf-8').read().split('for path in sys.argv')[0])

# how a frame is judged: what a person would notice about it
def judge(path):
    w, h, ch, px = read_png(path)
    thing = wood = washed = dark = 0
    for i in range(0, len(px), ch):
        r, g, b = px[i], px[i + 1], px[i + 2]
        if max(r, g, b) < 20: continue
        thing += 1
        spread = max(r, g, b) - min(r, g, b)
        if min(r, g, b) > 170 and spread < 40: washed += 1
        elif r > g > b and (r - b) >= 30: wood += 1
        if max(r, g, b) < 70: dark += 1
    f = lambda n: round(n / max(thing, 1), 4)
    return {'pixels': thing, 'washed': f(washed), 'wood': f(wood), 'dark': f(dark)}
SENTENCE = 'Make me a simple three-legged wooden stool about 45 cm high.'
RIGS = [
    ('a', {'NEXA_KEY_LUX': '100', 'NEXA_EXPOSURE_BIAS': '-4',   'NEXA_FILL_SHARE': '0.6', 'NEXA_RIM_SHARE': '0.35'}),
    ('b', {'NEXA_KEY_LUX': '100', 'NEXA_EXPOSURE_BIAS': '-4.5', 'NEXA_FILL_SHARE': '0.8', 'NEXA_RIM_SHARE': '0.5'}),
    ('c', {'NEXA_KEY_LUX': '100', 'NEXA_EXPOSURE_BIAS': '-3',   'NEXA_FILL_SHARE': '0.6', 'NEXA_RIM_SHARE': '0.35'}),
    ('d', {'NEXA_KEY_LUX': '100', 'NEXA_EXPOSURE_BIAS': '-5',   'NEXA_FILL_SHARE': '1.0', 'NEXA_RIM_SHARE': '0.7'}),
]
rows = []
for name, env in RIGS:
    out = os.path.join(ROOT, 'builds', 'ue', 'rig-' + name)
    os.makedirs(out, exist_ok=True)
    e = dict(os.environ); e.update(env)
    subprocess.run([UE, PROJ, '-game', '-windowed', '-resx=1280', '-resy=720', '-nosplash',
                    '-NexaSay=' + SENTENCE, '-NexaThen=paint the seat black', '-NexaCapture=' + out,
                    '-abslog=' + os.path.join(ROOT, 'builds', 'ue', 'logs', 'rig-' + name + '.log')],
                   env=e, capture_output=True)
    shot = os.path.join(out, 'after.png')
    row = {'rig': name, **env}
    row.update(judge(shot) if os.path.exists(shot) else {'error': 'no frame'})
    rows.append(row); print(row)
json.dump({'run_utc': time.strftime('%Y-%m-%dT%H:%M:%SZ', time.gmtime()), 'rows': rows},
          open(os.path.join(ROOT, 'builds', 'ue', 'rig-sweep.json'), 'w', encoding='utf-8'), indent=2)
