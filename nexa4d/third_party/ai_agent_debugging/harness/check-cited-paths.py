# Agent harness (2026-10-23): every path a record cites in backticks, checked to exist. A path is a backticked word
# with a "/" in it; it is looked for under nexa4d/ and under the repository root. A path broken across two lines is
# joined first. Bare file names (no folder) are listed separately: they do not say where the file is.
#
#   python -I third_party/ai_agent_debugging/harness/check-cited-paths.py docs/baseline/OWNER-RUN-2026-10-23-1128-RECORD.md
import pathlib
import re
import sys

N4 = pathlib.Path(r"D:\personal project\NEXA-4\nexa4d")
ROOT = N4.parent
code = 0
for arg in sys.argv[1:]:
    doc = (N4 / arg) if not pathlib.Path(arg).is_absolute() else pathlib.Path(arg)
    text = doc.read_text(encoding="utf-8")
    joined = re.sub(r"-\n\s*", "-", text)   # a path split after a hyphen at the end of a line
    cited = re.findall(r"`([^`\n]+)`", joined)
    missing, bare = [], []
    for c in cited:
        c = c.strip()
        if " " in c or c.startswith(("-", "{", "[")):
            continue
        if "/" not in c:
            if re.search(r"\.(log|json|png|md|ps1|py|hpp|cpp|txt)$", c):
                bare.append(c)
            continue
        if not re.search(r"\.[A-Za-z0-9]+/?$|/$", c):
            continue
        if not ((N4 / c).exists() or (ROOT / c).exists()):
            missing.append(c)
    print(f"{arg}: {len(cited)} cited, {len(missing)} missing, {len(bare)} bare names")
    for m in missing:
        print(f"  MISSING {m}")
    for b in bare:
        print(f"  BARE    {b}")
    if missing:
        code = 1
sys.exit(code)
