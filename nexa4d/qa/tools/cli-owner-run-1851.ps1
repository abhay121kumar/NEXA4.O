# The owner's run of 2026-10-19 18:51 through the CLI (plan docs/roadmap/OWNER-RUN-2026-10-19-1851-GAPS-PLAN.md): the
# sentences of that run and the ones that follow from it, said in ONE `nexa converse` process on each of the six frozen
# homes, so a question asked by one turn is answered by the next and "take back" takes back the turn before. Judged:
# applied or not, what was asked (the record's "asked.needs"), and words of the reply. Record under -Out (default
# docs/results/asking/cli-owner-run-1851-<stamp>) with SHA256SUMS.
# 2026-10-22, the owner's ruling of that day (never ask first: assume by a reason that is said, build, and let the next
# words change it): the five turns that asked first now act and say what NEXA chose - "add door in back", "remove the
# window", "remove the walls", "add bathroom" - and their next words change what NEXA assumed, as they answered before.
# 2026-10-23, the owner's run of 22:55: "remove rood" is read as the Roof and done (never asked), and "remove the first
# floor" takes the floor away; each is taken back before the turns that follow, which stand on the roof and both floors.
#
#   powershell -NoProfile -ExecutionPolicy Bypass -File qa\tools\cli-owner-run-1851.ps1 [-Out <dir>]
param([string]$Out = '')
$ErrorActionPreference = 'Continue'
$env:NEXA_LEARNING_RECORD = 'off'   # a script neither feeds the record nor reads or writes taught words
$env:NEXA_APPROVE_EVERY_PROPOSAL = '1'   # 2026-10-30: this script is about the change path; each proposal is approved as made (the old immediate change)
$N4 = 'D:\personal project\NEXA-4\nexa4d'
$Nexa = Join-Path $N4 'builds\windows-x64\release\bin\nexa.exe'
$Fixtures = Join-Path $N4 'qa\tests\fixtures\baseline-v4-20261001'
$LiveFixtures = Join-Path $N4 'qa\tests\fixtures\live-variants-20261002'
$stamp = Get-Date -Format 'yyyyMMdd-HHmmss'
if (-not $Out) { $Out = Join-Path $N4 "docs\results\asking\cli-owner-run-1851-$stamp" }
New-Item -ItemType Directory -Force -Path $Out | Out-Null
if (-not (Test-Path -LiteralPath $Nexa)) { "nexa.exe not found at $Nexa - build first"; exit 1 }

# say, applied, asked (needs, or '' for none), words the reply must hold
$turns = @(
  @{ say = 'add door in back'; applied = $true; asked = ''; has = @('It goes on the Ground Floor, at the back.', 'NEXA chose where: ') },
  @{ say = 'add a door on the first floor at the front'; applied = $true; asked = ''; has = @('It goes on the First Floor, at the front') },
  @{ say = 'remove 1 window in front of house ground floor'; applied = $true; asked = ''; has = @('Took away a window on the Ground Floor at the front') },
  # 2026-10-23 (the owner's run of 22:55, under the ruling of 22 Oct): a near miss of one part's name is read and done, never asked
  @{ say = 'remove rood'; applied = $true; asked = ''; has = @('Read as "remove ', 'Took away the') },
  @{ say = 'take back'; applied = $true; asked = ''; has = @('Taken back') },
  @{ say = 'remove roof'; applied = $true; asked = ''; has = @('Took away the') },
  @{ say = 'take back'; applied = $true; asked = ''; has = @('Taken back: "remove roof"') },
  @{ say = 'no i wanted do it, remove the roof i want to see how it look , after then i will take back'; applied = $true; asked = ''; has = @('Read as "remove the roof"', 'Took away the') },
  @{ say = 'take back means what ever previous recent pompt i have given you need to undo'; applied = $false; asked = ''; has = @('already reads "take back"') },
  @{ say = 'take back'; applied = $true; asked = ''; has = @('Taken back: "remove the roof"') },
  @{ say = 'make roof flat'; applied = $true; asked = ''; has = @('now flat') },
  @{ say = 'take back'; applied = $true; asked = ''; has = @('Taken back: "make roof flat"') },
  @{ say = 'remove the window'; applied = $true; asked = ''; has = @('Took away a window on', 'NEXA chose which: ') },
  @{ say = 'first floor, back'; applied = $true; asked = ''; has = @('Took away a window on the First Floor at the back') },
  @{ say = 'remove the walls'; applied = $true; asked = ''; has = @('Took away the', 'so they went too') },
  # 2026-11-07, one brain: the CLI and the app answer "yes" with nothing offered in the shared dialogue's words (the app's,
  # pinned by the in-engine P10_24); until then this pinned the removed CLI copy's "nothing to change" (mistake 197). What it
  # stands for is checked too: the world does not change (same_hash: the hash of the turn before)
  @{ say = 'yes'; applied = $false; asked = ''; has = @('nothing to say yes to'); same_hash = $true },
  @{ say = 'take back'; applied = $true; asked = ''; has = @('Taken back') },
  # 2026-10-23 (the owner's runs of 18:51 and 22:55 asked for it): a floor is taken away with what stood only on it, and said
  @{ say = 'remove the first floor'; applied = $true; asked = ''; has = @('Took away the', 'take that back') },
  @{ say = 'take back'; applied = $true; asked = ''; has = @('Taken back') },
  # the owner's rerun of 21:47: a room's floor, now assumed and said, and a slip in the next words still changes it
  @{ say = 'add bathroom'; applied = $true; asked = ''; has = @('Added a bathroom', 'NEXA chose the') },
  @{ say = 'ground flor'; applied = $true; asked = ''; has = @('Added a bathroom', 'Ground Floor') }
)

function Converse([string]$Label, [string]$Understanding, [string[]]$Sentences) {
  $dir = Join-Path $Out $Label
  New-Item -ItemType Directory -Force -Path $dir | Out-Null
  $txt = Join-Path $dir 'converse.txt'
  $all = @('converse', $Understanding, $dir) + $Sentences
  $argLine = ($all | ForEach-Object { '"' + ($_ -replace '"', '\"') + '"' }) -join ' '
  $p = Start-Process -FilePath $Nexa -ArgumentList $argLine -NoNewWindow -PassThru -RedirectStandardOutput $txt -RedirectStandardError "$txt.err"
  $null = $p.Handle
  try { $p.PriorityClass = 'BelowNormal' } catch {}
  if (-not $p.WaitForExit(600000)) { $p.Kill(); return $null }
  $record = Join-Path $dir 'converse.json'
  if (-not (Test-Path -LiteralPath $record)) { return $null }
  return (Get-Content -LiteralPath $record -Raw -Encoding UTF8 | ConvertFrom-Json).turns
}

$rows = @(); $allPass = $true
function Row([string]$Answer, [string]$What, [bool]$Pass, [string]$Detail) {
  $script:rows += [pscustomobject]@{ Answer = $Answer; What = $What; Pass = $Pass; Detail = $Detail }
  if (-not $Pass) { $script:allPass = $false }
}

$answers = @(@('run1-20261001-0054', $Fixtures), @('run2-20261001-0113', $Fixtures), @('run3-20261001-0134', $Fixtures), @('owner-20260930-2328', $Fixtures),
             @('live1-20261002-0407', $LiveFixtures), @('live2-20261002-0525', $LiveFixtures))
foreach ($answer in $answers) {
  $run = $answer[0]
  $src = Join-Path $answer[1] "$run.json"
  $t = Converse "$run" $src @($turns | ForEach-Object { $_.say })
  if ($null -eq $t) { Row $run 'the conversation ran' $false 'no record (the process failed or timed out)'; continue }
  Row $run 'the home was built' ([bool]$t[0].applied) "$($t[0].pieces) pieces"
  for ($i = 0; $i -lt $turns.Count; $i++) {
    $turn = $t[1 + $i]; $exp = $turns[$i]; $what = "'$($exp.say)'"
    if ($null -eq $turn) { Row $run $what $false 'no record of this turn'; continue }
    $ok = ($turn.applied -eq [bool]$exp.applied); $detail = "applied=$($turn.applied); $($turn.reply)"
    $needs = if ($turn.PSObject.Properties['asked']) { [string]$turn.asked.needs } else { '' }
    $ok = $ok -and ($needs -eq [string]$exp.asked); $detail += " | asked '$needs' (expected '$($exp.asked)')"
    foreach ($s in @($exp.has)) { if ($s) { $hasIt = $turn.reply.Contains($s); $ok = $ok -and $hasIt; $detail += " | says '$s': $(if ($hasIt) { 'yes' } else { 'NO' })" } }
    if ($exp.same_hash) { $same = $turn.hash -eq $t[$i].hash; $ok = $ok -and $same; $detail += " | the world unchanged: $(if ($same) { 'yes' } else { "NO ($($t[$i].hash) -> $($turn.hash))" })" }
    Row $run $what $ok $detail
  }
  # what "take back" gives back is the world as it was: the hash after the last take back equals the hash before "remove the walls"
  # (the turn before it: since 2026-10-22 "remove the walls" is made at once, so its own turn already holds the changed world)
  # found by its words, not by its number (2026-10-24: two turns added before it moved it by one)
  $wallsAt = -1; for ($k = 0; $k -lt $turns.Count; $k++) { if ($turns[$k].say -eq 'remove the walls') { $wallsAt = $k; break } }
  $beforeWalls = $t[$wallsAt].hash; $afterBack = $t[$wallsAt + 3].hash
  Row $run 'take back after the walls gives the same world back' ($beforeWalls -eq $afterBack) "hash before 'remove the walls' $beforeWalls, after 'take back' $afterBack"
}

$lines = @("# The owner's run of 2026-10-19 18:51 through the CLI ($stamp)", '',
  'Each frozen home is built, then the turns are said in one ``nexa converse`` process. No model, no Studio.', '',
  '| answer | what | pass | detail |', '|---|---|---|---|')
foreach ($r in $rows) { $lines += "| $($r.Answer) | $($r.What) | $(if ($r.Pass) { 'yes' } else { 'NO' }) | $(($r.Detail -replace '\|', '/') -replace '\r?\n', ' ') |" }
$passed = @($rows | Where-Object { $_.Pass }).Count
$lines += ''; $lines += "Passed: $passed of $($rows.Count)."
$lines | Set-Content -LiteralPath (Join-Path $Out 'SUMMARY.md') -Encoding utf8
$rows | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath (Join-Path $Out 'record.json') -Encoding utf8
Get-ChildItem -LiteralPath $Out -Recurse -File | Where-Object { $_.Name -ne 'SHA256SUMS' } | ForEach-Object {
  "$((Get-FileHash -LiteralPath $_.FullName -Algorithm SHA256).Hash.ToLower())  $($_.FullName.Substring($Out.Length + 1).Replace('\', '/'))"
} | Set-Content -LiteralPath (Join-Path $Out 'SHA256SUMS') -Encoding utf8
"cli-owner-run-1851: $passed of $($rows.Count) pass -> $Out"
if ($allPass) { exit 0 } else { exit 1 }
