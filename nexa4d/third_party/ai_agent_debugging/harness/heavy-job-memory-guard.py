# Agent harness (2026-11-15; its numbers changed 2026-11-16 at the owner's word): a hook of the assistant tool, run BEFORE every
# PowerShell and Bash tool call (registered under "hooks" > "PreToolUse" in the assistant tool's settings file on D:). It refuses
# a command of the AI agent that would start a heavy job of NEXA's - the language model, the app, a Studio build or
# test run - when another heavy job is already running, or when the PC has too little free memory, and says what is
# free and which programs hold the most.
#
# Why (mistake 257 of docs/roadmap/N7-AI-AGENT-MISTAKES-AND-RULES-FOR-N8.md): on 2026-11-15 at 18:36 the agent started
# NEXA's picture model two minutes after an hour of app and model runs, without looking at the machine. The disk stopped
# answering twice (System log, stornvme 129, 18:36:37 and 18:36:47) and Windows crashed and restarted at 18:37 (bugcheck
# 0x1A, 0x6001, status 0xC0000185: a page could not be read back). The owner: "debug this and next time don't repeat
# this mistake".
#
# The numbers (mistake 260): the first version asked for each model's file size and 1000 MB on top (5.5 GB for the
# language model, 7.9 GB with the app). The owner, 2026-11-16: "i don't think you have calculated correctly ... i don't
# think we required 6GB space memory to run this script, i okay if it take long". The logs agree with the owner: on
# 2026-11-15 at 17:45 the app and the language model (7.7 GB together) were started with 4.1 GB free, ran for an hour
# with 49 MB to 2.4 GB free, and every check passed; a model's file is read from the disk as it is needed, so with less
# free memory it runs slower, not wrongly. So the least free memory for a job with a model is now the lowest on record
# at which such a load started and ran to its end (4.1 GB, taken as 4000 MB); the app alone keeps what its own log says
# it uses and 1000 MB.
#
# The picture model's own start is guarded where it happens, in devops/tools/resources-tool.ps1 (Start-PictureModel).
# It only reads; it starts and changes nothing.
#
#   (hook input JSON on stdin) | C:\Python313\python.exe -I third_party/ai_agent_debugging/harness/heavy-job-memory-guard.py
import ctypes
import json
import re
import subprocess
import sys

PROJECT_PLACES = ("personal project\\nexa-4", "personal-project-nexa-4")   # the folder, and its transcript folder's name
MODEL_JOB_LEAST_FREE_MB = 4000   # the lowest free memory on record at which the app and the language model started and ran (4.1 GB, 2026-11-15 17:45)
APP_JOB_LEAST_FREE_MB = 3400     # the Studio's own memory while a house stands (its log, 2026-11-15: 2,317 MB) and 1000 MB
HEAVY_PROGRAMS = ("llama-server", "unrealeditor", "unrealeditor-cmd")   # one heavy job at a time: none of these may be running
# what starts a heavy job: (a name for the message, the words in the command, the least free memory it is started with)
JOBS = (
    ("NEXA's app test cases with the brief asked live (the app and the language model)",
     re.compile(r"run-all\.ps1|acceptance-journeys\.ps1(?![^\n]*LOOK-REF3)|nexa-test-cases\.ps1(?![^\n]*LOOK-REF3)", re.IGNORECASE), MODEL_JOB_LEAST_FREE_MB),
    ("the language model (nexa understand, the knowledge reader, a model bench)",
     re.compile(r"nexa(\.exe)?[\"']?\s+[\"']?(understand|converse)\b|read_requirements\.py|knowledge-read-watched|lm-eval-watched|live-speed-run|brief-exam-run|model-thread-bench|cli-understand-check", re.IGNORECASE), MODEL_JOB_LEAST_FREE_MB),
    ("the app, a Studio build or the in-engine tests",
     re.compile(r"UnrealEditor|studio-one-test-watched|ue-build-and-test|friday-chain|run-nexa\.(cmd|ps1)|owner-launch-check|verify-studio-build|nexa-test-cases\.ps1|acceptance-journeys\.ps1|\bBuild\.bat\b", re.IGNORECASE), APP_JOB_LEAST_FREE_MB),
)
# a command that only reads such a script or its log (grep, sed, Get-Content) starts nothing and is let through: a job is
# looked for only in a command that starts something - Start-Process, powershell -File, the call operator, cmd /c, bash,
# python, or nexa.exe itself
LAUNCHES = re.compile(r"\bstart-process\b|\s-file\s|(^|[;({|\n])\s*&\s*[\"'$(]|\bcmd(\.exe)?[\"']?\s+/c\b|\bbash\s|python(\.exe)?[\"']?\s|nexa\.exe[\"']?\s",
                      re.IGNORECASE)


class MemoryStatus(ctypes.Structure):
    _fields_ = [("dwLength", ctypes.c_ulong), ("dwMemoryLoad", ctypes.c_ulong), ("ullTotalPhys", ctypes.c_ulonglong),
                ("ullAvailPhys", ctypes.c_ulonglong), ("ullTotalPageFile", ctypes.c_ulonglong),
                ("ullAvailPageFile", ctypes.c_ulonglong), ("ullTotalVirtual", ctypes.c_ulonglong),
                ("ullAvailVirtual", ctypes.c_ulonglong), ("ullAvailExtendedVirtual", ctypes.c_ulonglong)]


def free_mb():
    status = MemoryStatus()
    status.dwLength = ctypes.sizeof(MemoryStatus)
    ctypes.windll.kernel32.GlobalMemoryStatusEx(ctypes.byref(status))
    return int(status.ullAvailPhys / (1024 * 1024))


def programs():
    """Every running program's name with the memory it holds in MB, summed over its processes, from Windows' task list."""
    try:
        listing = subprocess.run(["tasklist", "/FO", "CSV", "/NH"], capture_output=True, timeout=6).stdout.decode("mbcs", "replace")
    except (OSError, subprocess.SubprocessError):
        return {}
    held = {}
    for line in listing.splitlines():
        cells = [cell.strip('"') for cell in line.split('","')]
        if len(cells) < 5:
            continue
        digits = re.sub(r"[^0-9]", "", cells[4])
        if digits:
            name = re.sub(r"\.exe$", "", cells[0], flags=re.IGNORECASE)
            held[name] = held.get(name, 0) + int(digits) // 1024
    return held


def refuse(reason):
    print(json.dumps({"hookSpecificOutput": {"hookEventName": "PreToolUse", "permissionDecision": "deny",
                                             "permissionDecisionReason": reason}}))


def main():
    try:
        hook_input = json.loads(sys.stdin.buffer.read().decode("utf-8-sig", errors="replace"))
    except ValueError:
        return
    place = (str(hook_input.get("cwd", "")) + " " + str(hook_input.get("transcript_path", ""))).replace("/", "\\").lower()
    command = str((hook_input.get("tool_input") or {}).get("command", ""))
    if not any(known in place for known in PROJECT_PLACES) and "nexa-4" not in command.lower():
        return
    if not LAUNCHES.search(command):
        return
    for name, words, least_free in JOBS:
        if not words.search(command):
            continue
        held = programs()
        running = [program for program in held if program.lower() in HEAVY_PROGRAMS]
        if running:
            refuse(f"NOT STARTED: this command would start {name}, and another heavy job is already running "
                   f"({', '.join(running)}). Only one runs at a time (mistake 257: Windows crashed on 2026-11-15). "
                   "Wait for it to end; do not stop a program the owner started.")
            return
        free = free_mb()
        if free >= least_free:
            return
        largest = ", ".join(f"{program} {mb} MB" for program, mb in sorted(held.items(), key=lambda item: -item[1])[:5]) or "not read"
        refuse(f"NOT STARTED: this command would start {name}; it is started with {least_free} MB of free memory or "
               f"more, and {free} MB is free now. The largest programs now: {largest}. Do not work round this check "
               "and do not close the owner's programs: do the work that needs no heavy job, and tell the owner plainly "
               "what is free, what is needed and which programs hold the memory.")
        return


if __name__ == "__main__":
    main()
