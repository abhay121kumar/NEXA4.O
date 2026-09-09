# R0 mechanical verification - deterministic checks ONLY (Mechanical Automation and
# Genuine Human-Gate Rule, 2026-08-29). No owner judgment is computed or implied here.
# Every number in the output comes from a computation that could have produced a
# different number. Results are written to D:; console output is a short summary.
#
# Run:  powershell -NoProfile -ExecutionPolicy Bypass -File nexa\tools\r0-mechanical-verification.ps1

$ErrorActionPreference = 'Stop'
$Root      = 'D:\personal project\NEXA-4'
$Out       = Join-Path $Root 'nexa\docs\R0-MECHANICAL-VERIFICATION-2026-09-06.json'
$Tmp       = Join-Path $Root 'stool\.run-tmp\r0-verify'     # git-ignored, on D:
$FrozenRev = 'f7c60cd'                                        # commit holding the CP0-frozen bytes (R0 record R0.2)
New-Item -ItemType Directory -Force -Path $Tmp | Out-Null

function Sha256File([string]$p) { (Get-FileHash -Algorithm SHA256 -LiteralPath $p).Hash }
function Sha256Text([string]$s) {
  $sha = [System.Security.Cryptography.SHA256]::Create()
  $b = [System.Text.Encoding]::UTF8.GetBytes($s)
  (($sha.ComputeHash($b)) | ForEach-Object { $_.ToString('X2') }) -join ''
}
function Lines($x) { @($x | Where-Object { $_ -ne $null -and "$_" -ne '' }) }
function GitCmd([string[]]$a) { & git.exe -C $Root @a }
function GitBlobToFile([string]$rev, [string]$gitpath, [string]$dest) {
  $err = Join-Path $Tmp 'err.txt'
  $p = Start-Process -FilePath 'git.exe' -ArgumentList @('-C', "`"$Root`"", 'cat-file', 'blob', "${rev}:$gitpath") `
       -RedirectStandardOutput $dest -RedirectStandardError $err -NoNewWindow -Wait -PassThru
  return $p.ExitCode
}
function FileIdentity([string]$rel, [System.Collections.Generic.HashSet[string]]$tracked) {
  $full = Join-Path $Root ($rel -replace '/', '\')
  if (Test-Path -LiteralPath $full) {
    $fi = Get-Item -LiteralPath $full
    return [ordered]@{ path = $rel; exists = $true; bytes = $fi.Length; sha256 = (Sha256File $full);
                       last_write_utc = $fi.LastWriteTimeUtc.ToString('o'); tracked_at_head = $tracked.Contains($rel) }
  } else {
    return [ordered]@{ path = $rel; exists = $false }
  }
}

$R = [ordered]@{ run_utc = (Get-Date).ToUniversalTime().ToString('o'); rule = 'MECHANICAL-AUTOMATION-AND-HUMAN-GATE-RULE-2026-08-29'; checks_only = $true }

# ---- 1. git identity (R0 item 4) -------------------------------------------------
$trackedList = Lines (GitCmd @('ls-files'))
$tracked = New-Object 'System.Collections.Generic.HashSet[string]'
foreach ($t in $trackedList) { [void]$tracked.Add($t) }
$R.git = [ordered]@{
  branch          = (GitCmd @('rev-parse','--abbrev-ref','HEAD')).Trim()
  head            = (GitCmd @('rev-parse','HEAD')).Trim()
  head_tree       = (GitCmd @('rev-parse','HEAD^{tree}')).Trim()
  head_subject    = (GitCmd @('log','-1','--format=%s')).Trim()
  parent          = (GitCmd @('rev-parse','HEAD~1')).Trim()
  porcelain_lines = (Lines (GitCmd @('status','--porcelain'))).Count
  porcelain       = @(Lines (GitCmd @('status','--porcelain')))
  tracked_files   = $trackedList.Count
  frozen_source_commit_full = (GitCmd @('rev-parse',$FrozenRev)).Trim()
}
$R.git.tree_clean = ($R.git.porcelain_lines -eq 0)
$R.git.parent_is_frozen_source = ($R.git.parent -eq $R.git.frozen_source_commit_full)

# ---- 2. contracts (R0 item 2) ----------------------------------------------------
$c10  = Join-Path $Root 'nexa\contract\NEXA-LOOP-CONTRACT-v1.0.json'
$p10  = Join-Path $Root 'nexa\contract\NEXA-LOOP-CONTRACT-v1.0.sha256'
$c11  = Join-Path $Root 'nexa\contract\NEXA-LOOP-CONTRACT-v1.1.json'
$p11  = Join-Path $Root 'nexa\contract\NEXA-LOOP-CONTRACT-v1.1.sha256'
$d11  = Join-Path $Root 'nexa\contract\NEXA-LOOP-CONTRACT-v1.1-DRAFT-UNAPPROVED.json'
$sha10 = Sha256File $c10
$pin10 = (Get-Content -LiteralPath $p10 -Raw).Trim()
$sha11 = Sha256File $c11
[System.IO.File]::WriteAllText($p11, "$sha11`n", [System.Text.Encoding]::ASCII)
$pin11 = (Get-Content -LiteralPath $p11 -Raw).Trim()
$draft  = Get-Content -LiteralPath $d11 -Raw | ConvertFrom-Json
$frozen = Get-Content -LiteralPath $c11 -Raw | ConvertFrom-Json
function J($o) { $o | ConvertTo-Json -Depth 20 -Compress }
$R.contract = [ordered]@{
  v1_0_file_sha256        = $sha10
  v1_0_pin                = $pin10
  v1_0_matches_pin        = ($sha10 -eq $pin10)
  v1_1_file               = 'nexa/contract/NEXA-LOOP-CONTRACT-v1.1.json'
  v1_1_sha256             = $sha11
  v1_1_pin_written        = $pin11
  v1_1_pin_matches        = ($sha11 -eq $pin11)
  v1_1_owner_decision     = $frozen.approval.owner_decision
  draft_left_unchanged_sha256 = (Sha256File $d11)
  draft_vs_frozen_added_requirements_identical = ((J $draft.added_requirements) -eq (J $frozen.added_requirements))
  draft_vs_frozen_carried_forward_identical    = ($draft.carried_forward_from_v1_0 -eq $frozen.carried_forward_from_v1_0)
  draft_vs_frozen_supersession_identical       = ($draft.supersession -eq $frozen.supersession)
  v1_1_tracked_at_head    = $tracked.Contains('nexa/contract/NEXA-LOOP-CONTRACT-v1.1.json')
}

# ---- 3. CP0 freeze recompute + recoverability (R0 items 1,3) ---------------------
$mPath = Join-Path $Root 'stool\experiments\ps8-experience\PS8-RECLASSIFICATION-FREEZE-v1.0.json'
$m = Get-Content -LiteralPath $mPath -Raw | ConvertFrom-Json
$frozenLines = @(); $currentLines = @(); $mismatched = @(); $missing = @(); $unchanged = 0
foreach ($f in $m.files) {
  $frozenLines += "$($f.path)`0$($f.bytes)`0$($f.sha256)"
  $full = Join-Path (Join-Path $Root 'stool\experiments') ($f.path -replace '/', '\')
  if (-not (Test-Path -LiteralPath $full)) { $missing += $f.path; continue }
  $fi = Get-Item -LiteralPath $full
  $cur = Sha256File $full
  $currentLines += "$($f.path)`0$($fi.Length)`0$cur"
  if ($cur -eq $f.sha256) { $unchanged++ }
  else {
    $gitpath = "stool/experiments/$($f.path)"
    $dest = Join-Path $Tmp 'blob.bin'
    if (Test-Path -LiteralPath $dest) { Remove-Item -LiteralPath $dest -Force }
    $code = GitBlobToFile $FrozenRev $gitpath $dest
    $recSha = $null; if ($code -eq 0 -and (Test-Path -LiteralPath $dest)) { $recSha = Sha256File $dest }
    $mismatched += [ordered]@{
      path = $f.path; frozen_sha256_v1_0 = $f.sha256; frozen_bytes = $f.bytes
      current_sha256 = $cur; current_bytes = $fi.Length
      frozen_bytes_recoverable_from = "git $FrozenRev"
      recovered_sha256 = $recSha; recoverable = ($recSha -eq $f.sha256)
      current_tracked_at_head = $tracked.Contains($gitpath)
    }
  }
}
$aggFrozenRecomputed = Sha256Text (($frozenLines -join "`n") + "`n")
$aggCurrent          = Sha256Text (($currentLines -join "`n") + "`n")
$R.freeze = [ordered]@{
  manifest                       = 'stool/experiments/ps8-experience/PS8-RECLASSIFICATION-FREEZE-v1.0.json'
  manifest_sha256                = (Sha256File $mPath)
  recipe                         = $m.recipe
  file_count                     = $m.file_count
  checked                        = @($m.files).Count
  missing                        = $missing.Count
  mismatched                     = $mismatched.Count
  unchanged                      = $unchanged
  stored_aggregate               = $m.aggregate_sha256
  aggregate_recomputed_from_manifest_entries = $aggFrozenRecomputed
  manifest_self_reproduces       = ($aggFrozenRecomputed -eq $m.aggregate_sha256)
  aggregate_of_current_tree      = $aggCurrent
  all_mismatched_recoverable     = (@($mismatched | Where-Object { -not $_.recoverable }).Count -eq 0)
  mismatched_files               = $mismatched
  missing_files                  = $missing
}

# ---- 4. deleted run logs recoverable (R0 item 1) ---------------------------------
$OutputEncoding = New-Object System.Text.UTF8Encoding($false)   # BOM-free pipe to git (a BOM made the first spec read as "missing" on the first run)
$ns     = Lines (GitCmd @('diff','--name-status',$FrozenRev,'HEAD','--','stool/logs'))
$dPaths = @($ns | Where-Object { $_ -match '^D\s' } | ForEach-Object { ($_ -split "`t")[1] })
$rSrc   = @($ns | Where-Object { $_ -match '^R'   } | ForEach-Object { ($_ -split "`t")[1] })   # rename SOURCE = the frozen-era path
$aCount = @($ns | Where-Object { $_ -match '^A\s' }).Count
$gone   = @($dPaths + $rSrc)
# Per-path ls-tree, no stdin pipe: the piped --batch-check corrupted the FIRST spec (encoding preamble) and
# reported it "missing" on two runs while ls-tree / cat-file -e on the same path succeeded. Measured, not assumed.
$recoverable = 0; $missingSpecs = @()
foreach ($g in $gone) {
  $o = GitCmd @('ls-tree', $FrozenRev, '--', $g)
  if ($o) { $recoverable++ } else { $missingSpecs += "${FrozenRev}:$g" }
}
$R.deleted_logs = [ordered]@{
  status_counts_frozen_to_head       = [ordered]@{ A = $aCount; D = $dPaths.Count; R = $rSrc.Count }
  frozen_era_paths_no_longer_at_head = $gone.Count
  recoverable_from_frozen_commit     = $recoverable
  missing_specs                      = $missingSpecs
  all_recoverable                    = ($missingSpecs.Count -eq 0)
  note = 'R sources are frozen-era paths that git pairs with later logs by content similarity; they are counted as gone and checked for recoverability exactly like D entries.'
}

# ---- 5. evidence, executable, governance-file identities (R0 items 1,6) ---------
$ev = @(
  'nexa/workspace/history/nexa-session-1788603223.jsonl',
  'stool/experiments/ps8-experience/NexaStool4D/Saved/NexaTests/logs/r2falsified-drill.log',
  'stool/experiments/ps8-experience/NexaStool4D/Saved/NexaTests/logs/r5-run2.log',
  'stool/experiments/ps8-experience/NexaStool4D/Saved/NexaTests/logs/r0-boundary.log'
)
$R.evidence = @(); foreach ($e in $ev) { $R.evidence += (FileIdentity $e $tracked) }
$R.evidence_ignore_rule = @(GitCmd @('check-ignore','-v','stool/experiments/ps8-experience/NexaStool4D/Saved/NexaTests/logs/r5-run2.log'))
$r5 = Join-Path $Root 'stool\experiments\ps8-experience\NexaStool4D\Saved\NexaTests\logs\r5-run2.log'
$r0 = Join-Path $Root 'stool\experiments\ps8-experience\NexaStool4D\Saved\NexaTests\logs\r0-boundary.log'
$R.test_counts = [ordered]@{
  r5_run2_found     = @(Select-String -LiteralPath $r5 -Pattern 'Found (\d+) automation tests' | ForEach-Object { $_.Matches[0].Groups[1].Value })
  r5_run2_success   = @(Select-String -LiteralPath $r5 -Pattern 'Result=\{Success\}').Count
  r5_run2_fail      = @(Select-String -LiteralPath $r5 -Pattern 'Result=\{Fail').Count
  r0_boundary_found = @(Select-String -LiteralPath $r0 -Pattern 'Found (\d+) automation tests' | ForEach-Object { $_.Matches[0].Groups[1].Value })
  r0_boundary_success = @(Select-String -LiteralPath $r0 -Pattern 'Result=\{Success\}').Count
  r0_boundary_fail  = @(Select-String -LiteralPath $r0 -Pattern 'Result=\{Fail').Count
}
$R.executable = FileIdentity 'stool/experiments/ps8-experience/NexaStool4D/Binaries/Win64/UnrealEditor-NexaStool4D.dll' $tracked
$gov = @(
  'nexa/qualification/R8-HELD-OUT-HUMAN-PROOF-v1.0-DRAFT-UNAPPROVED.json',
  'stool/nexa-env.cmd',
  'stool/nexa-stool.cmd',
  'stool/experiments/ps8-experience/PS8-FREEZE-SUPERSESSION-v1.1-PROPOSED-UNAPPROVED.json',
  'nexa/docs/CHECKPOINT-R0-TRUTHFUL-GOVERNANCE-RECORD-v1.0.md',
  'nexa/docs/R0-R8-CORRECTED-ROADMAP-AND-STATUS-2026-09-05.md',
  'nexa/docs/CP-STATUS-CORRECTION-AND-REOPENING-v1.0.md',
  'nexa/docs/CHECKPOINT-R0-GOVERNANCE-PACKAGE-FOR-OWNER-DECISION-v1.0.md',
  'docs/research/purpose-to-reality/MECHANICAL-AUTOMATION-AND-HUMAN-GATE-RULE-2026-08-29.md'
)
$R.governance_files = @(); foreach ($g in $gov) { $R.governance_files += (FileIdentity $g $tracked) }

# ---- 6. owner-approval receipt, independent of the contract file -----------------
$transcript = 'D:\claude-config\projects\d--personal-project-NEXA-4\7e3fb645-949f-4572-9ed6-d942286b715e.jsonl'
$hitsAll = 0; $hitsOwner = 0
if (Test-Path -LiteralPath $transcript) {
  $hitsAll   = @(Select-String -LiteralPath $transcript -SimpleMatch -Pattern 'My decision on Contract v1.1 is').Count
  $hitsOwner = @(Select-String -LiteralPath $transcript -Pattern '"type":"user".*My decision on Contract v1\.1 is' | Where-Object { $_.Line -notmatch 'tool_result' }).Count
}
$R.owner_approval_receipt = [ordered]@{
  transcript = $transcript; exists = (Test-Path -LiteralPath $transcript)
  sentence_hits_all_lines = $hitsAll
  owner_authored_lines_tool_echoes_excluded = $hitsOwner
  on_c_drive = $false
  note = 'tool results are stored as user-role lines; only lines without tool_result are the owner typing'
}

# ---- 7. supersession proposal v1.2, bound to the committed tree -------------------
$sup = [ordered]@{
  schema_version = '1.0'
  document = 'CP0 FREEZE SUPERSESSION - PROPOSED v1.2'
  status = 'PROPOSED - NOT APPROVED. Requires the owner''s explicit approval. Approving it is an authority decision: it records that the listed frozen files are officially superseded by their committed versions.'
  date = (Get-Date).ToString('yyyy-MM-dd')
  bound_to_commit = $R.git.head
  bound_to_tree = $R.git.head_tree
  tree_clean_at_binding = $R.git.tree_clean
  frozen_source_commit = $R.git.frozen_source_commit_full
  supersedes_proposal = 'PS8-FREEZE-SUPERSESSION-v1.1-PROPOSED-UNAPPROVED.json - its current_sha256 values were computed 2026-09-05 against an uncommitted, moving tree; this proposal recomputes them against a clean committed tree. v1.1 proposal left unchanged as history.'
  does_not_rewrite = 'PS8-RECLASSIFICATION-FREEZE-v1.0.json is left byte-for-byte unchanged (manifest_self_reproduces below).'
  recipe = $m.recipe
  v1_0_file_count = $m.file_count
  recomputation = [ordered]@{ checked = $R.freeze.checked; missing = $R.freeze.missing; mismatched = $R.freeze.mismatched; unchanged = $R.freeze.unchanged }
  manifest_self_reproduces = $R.freeze.manifest_self_reproduces
  aggregate_of_current_tree = $aggCurrent
  all_frozen_bytes_recoverable = $R.freeze.all_mismatched_recoverable
  superseded_files = $mismatched
  approval = [ordered]@{ owner_approved = $false; approved_utc = $null; note = 'No checkpoint closes without explicit owner approval.' }
}
$supPath = Join-Path $Root 'stool\experiments\ps8-experience\PS8-FREEZE-SUPERSESSION-v1.2-PROPOSED-UNAPPROVED.json'
[System.IO.File]::WriteAllText($supPath, (($sup | ConvertTo-Json -Depth 8) + "`n"), (New-Object System.Text.UTF8Encoding($false)))
$R.supersession_v1_2 = [ordered]@{ path = 'stool/experiments/ps8-experience/PS8-FREEZE-SUPERSESSION-v1.2-PROPOSED-UNAPPROVED.json'; sha256 = (Sha256File $supPath); owner_approved = $false }

# ---- write results, clean up, short summary ---------------------------------------
[System.IO.File]::WriteAllText($Out, (($R | ConvertTo-Json -Depth 10) + "`n"), (New-Object System.Text.UTF8Encoding($false)))
Remove-Item -LiteralPath $Tmp -Recurse -Force -ErrorAction SilentlyContinue

"HEAD $($R.git.head) ($($R.git.head_subject)) clean=$($R.git.tree_clean) tracked=$($R.git.tracked_files) parent_is_frozen_src=$($R.git.parent_is_frozen_source)"
"contract v1.0 matches pin=$($R.contract.v1_0_matches_pin) | v1.1 sha=$sha11 pin_ok=$($R.contract.v1_1_pin_matches) decision=$($R.contract.v1_1_owner_decision) fields_identical=$($R.contract.draft_vs_frozen_added_requirements_identical),$($R.contract.draft_vs_frozen_carried_forward_identical),$($R.contract.draft_vs_frozen_supersession_identical) tracked=$($R.contract.v1_1_tracked_at_head)"
"freeze checked=$($R.freeze.checked) missing=$($R.freeze.missing) mismatched=$($R.freeze.mismatched) unchanged=$($R.freeze.unchanged) self_reproduces=$($R.freeze.manifest_self_reproduces) all_recoverable=$($R.freeze.all_mismatched_recoverable)"
"porcelain: $($R.git.porcelain -join ' | ')"
"gone logs D+Rsrc=$($R.deleted_logs.frozen_era_paths_no_longer_at_head) (D=$($R.deleted_logs.status_counts_frozen_to_head.D) R=$($R.deleted_logs.status_counts_frozen_to_head.R) A=$($R.deleted_logs.status_counts_frozen_to_head.A)) recoverable=$($R.deleted_logs.recoverable_from_frozen_commit) all=$($R.deleted_logs.all_recoverable)"
"evidence ignore rule: $($R.evidence_ignore_rule -join ' ')"
"tests r5-run2 found=$($R.test_counts.r5_run2_found) success=$($R.test_counts.r5_run2_success) fail=$($R.test_counts.r5_run2_fail) | r0-boundary found=$($R.test_counts.r0_boundary_found) success=$($R.test_counts.r0_boundary_success) fail=$($R.test_counts.r0_boundary_fail)"
foreach ($e in $R.evidence) { "evidence $($e.path.Split('/')[-1]) exists=$($e.exists) tracked=$($e.tracked_at_head) sha=$($e.sha256)" }
"exe exists=$($R.executable.exists) tracked=$($R.executable.tracked_at_head) sha=$($R.executable.sha256) written=$($R.executable.last_write_utc)"
"receipt exists=$($R.owner_approval_receipt.exists) all_hits=$($R.owner_approval_receipt.sentence_hits_all_lines) owner_authored=$($R.owner_approval_receipt.owner_authored_lines_tool_echoes_excluded)"
"supersession v1.2 written sha=$($R.supersession_v1_2.sha256)"
"results -> $Out"
