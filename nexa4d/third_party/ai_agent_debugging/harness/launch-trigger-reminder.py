# Agent harness (2026-11-15; its words changed 2026-11-16): a hook of the assistant tool, run after every PowerShell and Bash
# tool call (registered under "hooks" > "PostToolUse" in the assistant tool's settings file on D:). When a command inside NEXA-4
# starts a process with Start-Process and does not wait for it in the same command, or starts it hidden or minimised,
# it tells the agent at once how the owner wants a long job run: in a terminal window the owner can see, waited for in
# the same command, nothing in the background (the owner, 2026-11-16: "foreground means in the ui i can see the
# terminal which ever you are running the script for long time"; mistakes 251, 257 and 258 of
# docs/roadmap/N7-AI-AGENT-MISTAKES-AND-RULES-FOR-N8.md). Until 2026-11-16 it asked for one background trigger instead;
# the owner ended that way of waiting. It only reads its input and prints; it changes nothing.
#
#   (hook input JSON on stdin) | C:\Python313\python.exe -I third_party/ai_agent_debugging/harness/launch-trigger-reminder.py
import json
import re
import sys

PROJECT_PLACES = ("personal project\\nexa-4", "personal-project-nexa-4")   # the folder, and its transcript folder's name
STARTS = re.compile(r"\bstart-process\b", re.IGNORECASE)
WAITS = re.compile(r"-wait\b|\bwait-process\b", re.IGNORECASE)
OUT_OF_SIGHT = re.compile(r"-windowstyle\s+[\"']?(hidden|minimized)|-nonewwindow\b", re.IGNORECASE)
REMINDER = (
    "A process was just started with Start-Process, and either nothing waits for it in the same command or it runs "
    "out of the owner's sight (hidden, minimised, or with no window). The owner's rule of 2026-11-16: a script that "
    "will run TEN MINUTES OR MORE runs in a terminal window the owner can SEE (a shorter one is an ordinary foreground "
    "command with no window at all; third_party/ai_agent_debugging/harness/show-in-terminal.ps1, started "
    "with a normal window). The agent does NOT hold a command open waiting for it (the owner, 2026-11-16: 'you can stop "
    "and auto trigger when it complete, and every time you need to mention how much it will take'): it arms ONE trigger "
    "(a run_in_background command that only does Wait-Process on that id and prints the last lines of the log on D:), "
    "tells the owner what runs and how long it should take, and ends the turn. A script under ten minutes is an "
    "ordinary foreground command with no window. Never the Agent tool; never a job that runs out of the owner's sight."
)


def main():
    try:
        hook_input = json.loads(sys.stdin.buffer.read().decode("utf-8-sig", errors="replace"))
    except ValueError:
        return
    place = (str(hook_input.get("cwd", "")) + " " + str(hook_input.get("transcript_path", ""))).replace("/", "\\").lower()
    command = str((hook_input.get("tool_input") or {}).get("command", ""))
    if not any(known in place for known in PROJECT_PLACES) or not STARTS.search(command):
        return
    if not WAITS.search(command) or OUT_OF_SIGHT.search(command):
        print(json.dumps({"hookSpecificOutput": {"hookEventName": "PostToolUse", "additionalContext": REMINDER}}))


main()
