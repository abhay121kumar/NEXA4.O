# R0 closure verification - deterministic. Checks the five R0 pass conditions against the RECORDED
# owner decisions (nexa/docs/R0-OWNER-DECISIONS-2026-09-06.json), screens the commit set, and writes
# nexa/docs/R0-CLOSURE-VERIFICATION-2026-09-06.json. Verdict is CLOSABLE_PENDING_OWNER_COMMIT,
# CLOSED (when run with -Receipt after the owner's commit and the tree is clean), or HOLD with the exact
# reasons. It never records a decision; it only reads them.
#
# Lessons baked in (2026-09-06): never name a function like an executable (Git shadowed git.exe);
# never pipe specs into git via stdin from PS 5.1 (encoding preamble corrupted the first spec);
# never reuse an earlier porcelain count - always read a fresh one.
param([switch]$Receipt)

$ErrorActionPreference = 'Stop'
[Console]::OutputEncoding = [System.Text.Encoding]::UTF8   # verdict strings contain an em-dash; keep console output faithful
$Root = 'D:\personal project\NEXA-4'
$Out  = Join-Path $Root 'nexa\docs\R0-CLOSURE-VERIFICATION-2026-09-06.json'
# The first run (D1/D3 unrecorded) is preserved separately as
# nexa/docs/R0-CLOSURE-VERIFICATION-2026-09-06-NEGATIVE-CONTROL.json; later runs overwrite $Out only.
$FrozenRev = 'f7c60cd'
$BoundCommit = '5ed296de40fc25bd6678b893f9424ea821333a1f'

function Sha256File([string]$p) { (Get-FileHash -Algorithm SHA256 -LiteralPath $p).Hash }
function Sha256Text([string]$s) { $h=[System.Security.Cryptography.SHA256]::Create(); (($h.ComputeHash([System.Text.Encoding]::UTF8.GetBytes($s))) | ForEach-Object { $_.ToString('X2') }) -join '' }
function Lines($x) { @($x | Where-Object { $_ -ne $null -and "$_" -ne '' }) }
function GitCmd([string[]]$a) { & git.exe -C $Root @a }
function Rel([string]$rel) { Join-Path $Root ($rel -replace '/', '\') }
function OwnerLines([string]$phrase) {
  # owner-authored transcript lines containing the phrase: user-role, not a tool_result echo; all sessions of this project
  $dir = 'D:\claude-config\projects\d--personal-project-NEXA-4'
  if (-not (Test-Path -LiteralPath $dir)) { return -1 }
  $n = 0
  foreach ($f in Get-ChildItem -LiteralPath $dir -Filter '*.jsonl' -File) {
    $n += @(Select-String -LiteralPath $f.FullName -SimpleMatch -Pattern $phrase | Where-Object { $_.Line -match '"type":"user"' -and $_.Line -notmatch 'tool_result' }).Count
  }
  return $n
}

$reasons = @()
$R = [ordered]@{ run_utc = (Get-Date).ToUniversalTime().ToString('o'); mode = $(if ($Receipt) { 'receipt' } else { 'closure-check' }) }

# ---- recorded decisions ------------------------------------------------------------
$decPath = Join-Path $Root 'nexa\docs\R0-OWNER-DECISIONS-2026-09-06.json'
$dec = Get-Content -LiteralPath $decPath -Raw | ConvertFrom-Json
$D1 = $dec.decisions.D1_freeze_supersession_v1_2
$D2 = $dec.decisions.D2_evidence_log_custody
$D3 = $dec.decisions.D3_approve_r0_package
$R.decisions = [ordered]@{ D1 = $D1.decision; D2 = $D2.decision; D3 = $D3.decision }
if (-not $D1.decision) { $reasons += 'D1 not recorded' }
if (-not $D2.decision) { $reasons += 'D2 not recorded' }
if (-not $D3.decision) { $reasons += 'D3 not recorded' }
if ($D3.decision -and -not $D1.decision) { $reasons += 'D3 recorded before D1 - order violation' }

# receipts: every recorded decision must have verbatim owner words AND an owner-authored transcript line
$R.receipts = [ordered]@{}
foreach ($pair in @(@('D1',$D1), @('D2',$D2), @('D3',$D3))) {
  $name = $pair[0]; $d = $pair[1]
  if ($d.decision) {
    $words = [string]$d.owner_words_verbatim
    $hits = if ($words) { OwnerLines $words } else { 0 }
    $R.receipts[$name] = [ordered]@{ has_verbatim_words = [bool]$words; owner_authored_transcript_lines = $hits }
    if (-not $words) { $reasons += "$name recorded without verbatim owner words" }
    elseif ($hits -lt 1) { $reasons += "$name has no owner-authored transcript line matching its recorded words" }
  }
}

# ---- condition 1: owner approval of the package -------------------------------------
$c1 = ($D3.decision -eq 'APPROVE')
if (-not $c1) { $reasons += 'condition 1 (owner approves the governance package): D3 is not APPROVE' }

# ---- condition 2: frozen and current not confused -----------------------------------
$mech = Get-Content -LiteralPath (Join-Path $Root 'nexa\docs\R0-MECHANICAL-VERIFICATION-2026-09-06.json') -Raw | ConvertFrom-Json
$manifestPath = Rel 'stool/experiments/ps8-experience/PS8-RECLASSIFICATION-FREEZE-v1.0.json'
$manifestShaNow = Sha256File $manifestPath
$c2a = ($manifestShaNow -eq $mech.freeze.manifest_sha256)
if (-not $c2a) { $reasons += 'condition 2: v1.0 freeze manifest bytes changed since the mechanical pass' }
$supPath = Rel $D1.proposal_file
$supShaNow = Sha256File $supPath
$c2b = ($supShaNow -eq $D1.proposal_sha256_at_presentation)
if (-not $c2b) { $reasons += 'condition 2: supersession v1.2 proposal bytes changed after presentation to the owner' }
$sup = Get-Content -LiteralPath $supPath -Raw | ConvertFrom-Json
$drift = @()
foreach ($f in $sup.superseded_files) {
  $cur = Sha256File (Rel ("stool/experiments/" + $f.path))
  if ($cur -ne $f.current_sha256) { $drift += $f.path }
}
$c2c = ($drift.Count -eq 0)
if (-not $c2c) { $reasons += "condition 2: $($drift.Count) superseded file(s) drifted from the bytes the proposal binds to: $($drift -join ', ')" }
$c2d = ((GitCmd @('rev-parse','HEAD')).Trim() -eq $BoundCommit) -or $Receipt
if (-not $c2d) { $reasons += 'condition 2: HEAD is not the commit the supersession is bound to (and this is not a post-commit receipt run)' }
$c2 = $c2a -and $c2b -and $c2c -and $c2d
if ($D1.decision -eq 'APPROVE') {
  $appr = Rel 'stool/experiments/ps8-experience/PS8-FREEZE-SUPERSESSION-v1.2-OWNER-DECISION.json'
  if (-not (Test-Path -LiteralPath $appr)) { $reasons += 'D1 APPROVE recorded but the supersession owner-decision record file is missing'; $c2 = $false }
}

# ---- condition 3: recoverable history remains recoverable (re-measured, not quoted) ---
$manifest = Get-Content -LiteralPath $manifestPath -Raw | ConvertFrom-Json
$rec16 = 0; $mis16 = 0
foreach ($f in $manifest.files) {
  $cur = Sha256File (Rel ("stool/experiments/" + $f.path))
  if ($cur -ne $f.sha256) {
    $mis16++
    $tmp = Join-Path $Root 'stool\.run-tmp\r0-closure-blob.bin'
    New-Item -ItemType Directory -Force -Path (Split-Path $tmp) | Out-Null
    if (Test-Path -LiteralPath $tmp) { Remove-Item -LiteralPath $tmp -Force }
    $p = Start-Process -FilePath 'git.exe' -ArgumentList @('-C', "`"$Root`"", 'cat-file', 'blob', "${FrozenRev}:stool/experiments/$($f.path)") -RedirectStandardOutput $tmp -RedirectStandardError (Join-Path $Root 'stool\.run-tmp\r0-closure-err.txt') -NoNewWindow -Wait -PassThru
    if ($p.ExitCode -eq 0 -and (Sha256File $tmp) -eq $f.sha256) { $rec16++ }
  }
}
$ns = Lines (GitCmd @('diff','--name-status',$FrozenRev,$BoundCommit,'--','stool/logs'))
$gone = @($ns | Where-Object { $_ -match '^D\s' } | ForEach-Object { ($_ -split "`t")[1] }) + @($ns | Where-Object { $_ -match '^R' } | ForEach-Object { ($_ -split "`t")[1] })
$recLogs = 0; foreach ($g in $gone) { if (GitCmd @('ls-tree',$FrozenRev,'--',$g)) { $recLogs++ } }
$c3 = ($rec16 -eq $mis16) -and ($recLogs -eq $gone.Count)
$R.recoverability = [ordered]@{ frozen_files_mismatched = $mis16; frozen_files_recovered = $rec16; frozen_era_logs_gone = $gone.Count; frozen_era_logs_recoverable = $recLogs; evidence_logs_custody = 'hash-only per D2 (not recoverable from git; not claimed)' }
if (-not $c3) { $reasons += "condition 3: recoverability re-measure failed (frozen $rec16/$mis16, logs $recLogs/$($gone.Count))" }

# ---- condition 4: no machine-authored record impersonates owner authority -----------
$c4 = $true
foreach ($pair in @(@('D1',$D1), @('D2',$D2), @('D3',$D3))) {
  if ($pair[1].decision -and ($R.receipts[$pair[0]].owner_authored_transcript_lines -lt 1)) { $c4 = $false }
}
$v11 = Get-Content -LiteralPath (Rel 'nexa/contract/NEXA-LOOP-CONTRACT-v1.1.json') -Raw | ConvertFrom-Json
$v11hits = OwnerLines 'My decision on Contract v1.1 is'
if ($v11.approval.owner_decision -eq 'APPROVED' -and $v11hits -lt 1) { $c4 = $false; $reasons += 'condition 4: contract v1.1 approval has no owner-authored transcript line' }
if (-not $c4 -and -not ($reasons -match 'condition 4')) { $reasons += 'condition 4: a recorded decision lacks an owner-authored receipt' }

# ---- condition 5: drive-boundary exceptions explicit --------------------------------
$pkg = Get-Content -LiteralPath (Rel 'nexa/docs/CHECKPOINT-R0-GOVERNANCE-PACKAGE-FOR-OWNER-DECISION-v1.0.md') -Raw
$c5 = ($pkg -match 'Exception A') -and ($pkg -match 'Exception B') -and ($pkg -match 'Exception C') -and ($pkg -match 'Effect on item 5 — DECIDED')
if (-not $c5) { $reasons += 'condition 5: drive-boundary exceptions A/B/C or their owner decision are not all present in the package' }

$R.conditions = [ordered]@{ c1_owner_approves_package = $c1; c2_frozen_vs_current_not_confused = $c2; c3_history_recoverable = $c3; c4_no_impersonation = $c4; c5_drive_exceptions_explicit = $c5 }

# ---- fresh commit manifest and screening --------------------------------------------
$porc = Lines (GitCmd @('status','--porcelain','-uall'))
$allow = @('^\.gitignore$', '^\.claude/memory/', '^meta/memory/', '^nexa/docs/', '^nexa/tools/', '^nexa/contract/NEXA-LOOP-CONTRACT-v1\.1\.(json|sha256)$', '^stool/experiments/ps8-experience/PS8-FREEZE-SUPERSESSION-v1\.2-')
$forbid = @('NexaStool4D/Source/', 'NexaStool4D/Config/', '\.uproject$', '\.Build\.cs$', 'PS8-RECLASSIFICATION-FREEZE-v1\.0\.json', 'NEXA-LOOP-CONTRACT-v1\.0', 'NEXA-LOOP-CONTRACT-v1\.1-DRAFT', '^stool/logs/', '^nexa/workspace/', 'PS8-FREEZE-SUPERSESSION-v1\.1-')
$manifestRows = @(); $bad = @()
foreach ($line in $porc) {
  $status = $line.Substring(0,2); $path = $line.Substring(3)
  if ($path -match ' -> ') { $path = ($path -split ' -> ')[1] }
  $isForbidden = ($forbid | Where-Object { $path -match $_ }).Count -gt 0
  $isAllowed   = ($allow  | Where-Object { $path -match $_ }).Count -gt 0
  $class = if ($isForbidden) { 'FORBIDDEN' } elseif ($isAllowed) { 'governance' } else { 'UNEXPECTED' }
  if ($class -ne 'governance') { $bad += "$class $status $path" }
  $manifestRows += [ordered]@{ status = $status.Trim(); path = $path; class = $class }
}
$R.commit_manifest = [ordered]@{ porcelain_entries = $porc.Count; rows = $manifestRows; screening_failures = $bad }
if ($bad.Count -gt 0) { $reasons += "commit set screening: $($bad.Count) non-governance entr(y/ies): $($bad -join '; ')" }

# ---- verdict ------------------------------------------------------------------------
$allFive = $c1 -and $c2 -and $c3 -and $c4 -and $c5
if ($Receipt) {
  $head = (GitCmd @('rev-parse','HEAD')).Trim()
  $R.receipt = [ordered]@{ head = $head; tree_clean = ($porc.Count -eq 0) }
  if ($porc.Count -ne 0) { $reasons += 'receipt: working tree is not clean after the owner commit' }
  $verdict = if ($allFive -and $porc.Count -eq 0 -and $reasons.Count -eq 0) { "CLOSED - R0 closure receipt tied to commit $head" } else { 'HOLD — GOVERNANCE_NOT_APPROVED' }
} else {
  $verdict = if ($allFive -and $bad.Count -eq 0 -and $reasons.Count -eq 0) { 'CLOSABLE_PENDING_OWNER_COMMIT - commit the governance rows above, then run with -Receipt' } else { 'HOLD — GOVERNANCE_NOT_APPROVED' }
}
$R.reasons = $reasons
$R.verdict = $verdict
[System.IO.File]::WriteAllText($Out, (($R | ConvertTo-Json -Depth 8) + "`n"), (New-Object System.Text.UTF8Encoding($false)))
Remove-Item -LiteralPath (Join-Path $Root 'stool\.run-tmp\r0-closure-blob.bin') -Force -ErrorAction SilentlyContinue
Remove-Item -LiteralPath (Join-Path $Root 'stool\.run-tmp\r0-closure-err.txt') -Force -ErrorAction SilentlyContinue

"decisions D1=$($R.decisions.D1) D2=$($R.decisions.D2) D3=$($R.decisions.D3)"
"conditions c1=$c1 c2=$c2 c3=$c3 c4=$c4 c5=$c5 | recover frozen $rec16/$mis16 logs $recLogs/$($gone.Count)"
"commit manifest entries=$($porc.Count) screening_failures=$($bad.Count)"
foreach ($r in $reasons) { "reason: $r" }
"VERDICT: $verdict"
"results -> $Out"
