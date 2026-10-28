"""N8 step 6: the frozen modification script judged in the REAL Studio, from the run's own log.

The Studio is given, in this order: "take that back" (the negative control: nothing has been changed yet), the three
turns of the frozen N7 conversation, "make the first floor 50 metres taller" (the other negative control: refused,
nothing changes), then the five turns of the frozen modification script. Each step is logged by the game mode as

    NexaConversation: step <k> said "<sentence>" -> [(refused) ]<reply>
    NexaConversation: step <k> settled (conversation-<k>) - admitted, <n> entities in the world, hash <h>

and this reads those lines and judges what the frozen script states: applied or not, the world's content hash before
and after (taken back = exactly the world before turn 1; put back = exactly the world after it), and the reply's words.

    python qa/tools/judge-studio-modification.py <game.log> <out.json>
"""
import json
import re
import sys

SAID = re.compile(r'NexaConversation: step (\d+) said "(.*)" -> (\(refused\) )?(.*)$')
SETTLED = re.compile(r'NexaConversation: step (\d+) settled \(conversation-\d+\) - .*hash (\d+)')


def main(log_path, out_path):
    said, hashes = {}, {}
    with open(log_path, encoding='utf-8', errors='replace') as f:
        for line in f:
            m = SAID.search(line)
            if m:
                said[int(m.group(1))] = {'say': m.group(2), 'refused': bool(m.group(3)), 'reply': m.group(4).strip()}
            m = SETTLED.search(line)
            if m:
                hashes[int(m.group(1))] = m.group(2)
    rows = []

    def row(what, ok, detail):
        rows.append({'what': what, 'pass': bool(ok), 'detail': detail})

    # step k's sentence is said after picture k-1; the world after it is settled as step k
    def turn(k):
        return said.get(k, {}), hashes.get(k), hashes.get(k - 1)

    s, after, before = turn(1)
    row("control 'take that back' (nothing has been changed yet)", s and s['refused'] and 'nothing to take back' in s['reply'] and after == before,
        f"refused={s.get('refused')}; hash {'unchanged' if after == before else 'CHANGED'}; {s.get('reply', '(no line)')}")
    for k in (2, 3, 4):
        s, after, before = turn(k)
        row(f"N7 turn '{s.get('say', '?')}'", s and not s['refused'] and after != before, s.get('reply', '(no line)'))
    s, after, before = turn(5)
    row("control 'make the first floor 50 metres taller'", s and s['refused'] and 'too tall' in s['reply'] and after == before,
        f"refused={s.get('refused')}; hash {'unchanged' if after == before else 'CHANGED'}; {s.get('reply', '(no line)')}")
    before_turn1 = hashes.get(5)
    s, after1, _ = turn(6)
    # since 2026-10-28 the reply is the outcome contract (Requested / Assumed / Verified / Now, joined with " | " in the
    # log); the change's words "... Nothing else." stand inside its Verified block, and the reply ends with the Now line
    names = 'the Walls on the First Floor' in s.get('reply', '') and 'the Roof' in s.get('reply', '')
    ends = 'Nothing else' in s.get('reply', '')
    row("'Make the first floor 50 cm taller.'", s and not s['refused'] and after1 != before_turn1 and names and ends,
        f"names the first floor's walls and the roof: {'yes' if names else 'NO'}; says 'Nothing else': {'yes' if ends else 'NO'}; {s.get('reply', '(no line)')}")
    s, h, _ = turn(7)
    row("'take that back'", s and not s['refused'] and h == before_turn1 and 'as it was' in s.get('reply', ''),
        f"hash {'equals' if h == before_turn1 else 'DIFFERS FROM'} the world before turn 1; {s.get('reply', '(no line)')}")
    s, h, _ = turn(8)
    row("'put that back'", s and not s['refused'] and h == after1,
        f"hash {'equals' if h == after1 else 'DIFFERS FROM'} the world after turn 1; {s.get('reply', '(no line)')}")
    for k in (9, 10):
        s, after, before = turn(k)
        row(f"'{s.get('say', '?')}'", s and not s['refused'] and after != before, s.get('reply', '(no line)'))
    passed = sum(1 for r in rows if r['pass'])
    with open(out_path, 'w', encoding='utf-8') as f:
        json.dump({'log': log_path, 'passed': passed, 'of': len(rows), 'rows': rows, 'hashes': hashes}, f, indent=1)
    for r in rows:
        print(('PASS ' if r['pass'] else 'FAIL ') + r['what'] + ' | ' + r['detail'][:300])
    print(f'{passed} of {len(rows)}')
    return 0 if passed == len(rows) else 1


if __name__ == '__main__':
    sys.exit(main(sys.argv[1], sys.argv[2]))
