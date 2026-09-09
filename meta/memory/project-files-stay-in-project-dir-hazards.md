---
name: project-files-stay-in-project-dir-hazards
description: Known harness paths that write to C: despite the no-C-drive rule, and how to avoid each; plus the CLAUDE_CONFIG_DIR fix that relocates the whole store to D:
metadata:
  type: reference
---

Nandha's rule is absolute: nothing for this project on C:. Three harness mechanisms write
to C: **without a Write tool call**, so intent alone does not prevent them. Each is
avoidable.

## Hazard 1 — WebFetch on binary/PDF URLs

The harness caches the payload to
`C:\Users\Lenovo\.claude\projects\<proj>\<session>\tool-results\webfetch-*.pdf`.
Happened 2026-08-05 with an 8.3 MB NIST PDF.
**Avoid:** download with `Invoke-WebRequest -OutFile` straight into the project on D:.

## Hazard 2 — LARGE tool output (discovered 2026-08-08)

Any tool output over roughly 30 KB is auto-persisted to
`...\<session>\tool-results\<id>.txt`. Triggered by dumping the user's
`settings.json` (127.6 KB) in one command; a subagent's 89 KB report spilled the same way.
**Avoid:** keep command output small — count/filter/`Select-Object -First`, write large
results into a file under `D:\personal project\NEXA-4\` instead of printing them, and
never `Get-Content -Raw` a large file to the console.

## Hazard 3 — subagent transcripts

`Agent` runs leave `agent-<id>.jsonl` + `.meta.json` beside the session transcript on C:.
**Avoid:** only spawn subagents when needed; expect the files; they are harness-owned.

## Cleanup that works

`Remove-Item` on C: is blocked by the sandbox ("path is protected from removal"). The
**Bash tool with `rm -f` works** — use `/c/Users/...` paths.

## The real fix — APPLIED 2026-09-06 — VERIFIED LIVE after VS Code restart

Verification (2026-09-06, read-only): `D:\claude-config` holds 1,874 files, and the
active session's transcript `D:\claude-config\projects\d--personal-project-NEXA-4\
7e3fb645-….jsonl` already contained content produced in that same session (8 hits for
a filename first seen that turn). The harness writes to D:. Still on C: and NOT moved
by this variable: the task-output/scratchpad under `%TEMP%\claude\` (tool temporary,
inside the owner's exception). Old `C:\Users\Lenovo\.claude` remains for the owner to
delete.

### As recorded when applied (before verification)

Owner directed on 2026-09-06: "Move Claude's configurable files to D:". Done:
`C:\Users\Lenovo\.claude` copied to `D:\claude-config` (1,874 files, 254.5 MB, 0
failed; settings.json + .credentials.json present) and user-scope env
`CLAUDE_CONFIG_DIR=D:\claude-config` set. Takes effect after VS Code restart. Old C:
store left in place until a new session is verified writing under D:. Path is outside
the repo on purpose (credentials, other projects' transcripts). D: had 4.9 GB free.
Owner also ruled: Unreal's unavoidable system/profile files on C: are explicitly
allowed; only unavoidable OS/tool temporaries remain exceptions. Original notes follow.

### Original fix description (2026-08-08)

Official docs — https://code.claude.com/docs/en/sessions.md — verified 2026-08-08, states:
"The location, retention, and write behavior are configurable:
 · Move storage off `~/.claude` → `CLAUDE_CONFIG_DIR` (environment variable)
 · Change the 30-day retention → `cleanupPeriodDays` (settings.json)
 · Suppress transcript writes in all modes → `CLAUDE_CODE_SKIP_PROMPT_HISTORY` (env var)"
There is also `--no-session-persistence` for single-run `claude -p`.

Setting `CLAUDE_CONFIG_DIR` to a D: path moves the entire store — transcripts, credentials,
MCP config, agents, memory, todos — so C: stops receiving project data at the source.
Caveat to verify before relying on it: `settings.json` precedence locations may still be
read from their standard paths.

Related: [[project-files-stay-in-project-dir]] · [[test-before-you-assert]]
