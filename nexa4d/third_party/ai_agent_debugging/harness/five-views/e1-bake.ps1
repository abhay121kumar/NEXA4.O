# e1-bake.ps1 - experiment E1 of the five-views design (docs/roadmap/NEXA-FIVE-VIEWS-DESIGN-AND-EXPERIMENTS-2026-11-05.md):
# the exact NEXA house as a saved level of Static pieces in a throwaway project, a CPU Lightmass build run from the
# command line on the installed Unreal 5.8 only, with the memory of every engine process sampled each second, the disk
# measured before and after, and two pictures (baked indirect light on, then off) for the record.
#
#   powershell -File e1-bake.ps1 -Pilot -Step all                      one 4 m cube: proves the pipeline
#   powershell -File e1-bake.ps1 -Step all -Base 128 -Quality Medium   the house, lightmaps from a base of 128
#   -Step setup | level | bake | shots | all        -Sun morning|afternoon|evening|night     -Tag <name>
#
# Everything it writes is under third_party/ai_agent_debugging/scratch/five-views (the project, its caches, the results)
# and third_party/ai_agent_debugging/pictures/five-views; nothing under builds/, logs/ or C:. It ends by itself and
# writes its marker in `finally`, so a watcher on the marker fires on failure too.
param(
  [ValidateSet('setup', 'level', 'bake', 'shots', 'all')][string]$Step = 'all',
  [int]$Base = 128,
  [ValidateSet('Preview', 'Medium', 'High', 'Production')][string]$Quality = 'Medium',
  [ValidateSet('morning', 'afternoon', 'evening', 'night')][string]$Sun = 'evening',
  [switch]$Pilot,
  [string]$Tag = '',
  [string]$LevelName = '',
  [int]$BakeMaxSeconds = 14400,
  [switch]$BakeSunHidden,
  [string]$MovableSun = 'none',
  [double]$Ao = 0,
  [ValidateSet('none', 'cat', 'flat')][string]$Textures = 'none',
  [int]$ShotSeconds = 120
)
$ErrorActionPreference = 'Continue'
$Root = 'D:\personal project\NEXA-4\nexa4d'
$UE = 'E:\dekstop application\software\UE_5.8'
$Editor = "$UE\Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
$H = "$Root\third_party\ai_agent_debugging\harness\five-views"
$S = "$Root\third_party\ai_agent_debugging\scratch\five-views"
$P = "$S\FiveViews"
$Proj = "$P\FiveViews.uproject"
$Cache = "$S\ue-cache"
if (-not $Tag) { if ($Pilot) { $Tag = 'pilot' } else { $Tag = ('house-r{0}-{1}-{2}' -f $Base, $Quality, $Sun) } }
$R = "$S\results\$Tag"
$Pics = "$Root\third_party\ai_agent_debugging\pictures\five-views\$Tag"
# a fresh level name per run: the editor refuses to create a level over one that exists, even after a delete (the
# third pilot, 15:52), so the stamp makes every level step a new package; later steps name the level with -LevelName
if (-not $LevelName) {
  $stamp = Get-Date -Format 'HHmmss'
  if ($Pilot) { $LevelName = "Pilot_$stamp" } else { $LevelName = ('House495_r{0}_{1}_{2}' -f $Base, $Sun, $stamp) }
}
$Level = "/Game/Maps/$LevelName"
$log = "$R\e1-$Step.log"
$marker = "$R\e1-$Step.done"
$host.UI.RawUI.WindowTitle = "NEXA five-views E1: $Tag $Step"
New-Item -ItemType Directory -Force -Path $R, $Pics, "$Cache\DDC", "$Cache\Zen\Data", "$Cache\tmp", "$Cache\profile\LocalAppData", "$Cache\profile\AppData" | Out-Null
if (Test-Path -LiteralPath $marker) { Remove-Item -LiteralPath $marker -Force }
Set-Content -LiteralPath $log -Value '' -Encoding utf8
function Log([string]$m) { $line = "[$(Get-Date -Format 'HH:mm:ss')] $m"; Write-Host $line; Add-Content -LiteralPath $log -Value $line -Encoding utf8 }
# every cache of the engine on D:, under this experiment's own folder (the Studio pins the same names to builds/ue)
${env:UE-LocalDataCachePath} = "$Cache\DDC"; ${env:UE-SharedDataCachePath} = 'None'
$env:TMP = "$Cache\tmp"; $env:TEMP = "$Cache\tmp"
$env:LOCALAPPDATA = "$Cache\profile\LocalAppData"; $env:APPDATA = "$Cache\profile\AppData"

function FreeMB { return [int]((Get-CimInstance Win32_OperatingSystem).FreePhysicalMemory / 1024) }
function DiskFreeGB { return [math]::Round((Get-CimInstance Win32_LogicalDisk -Filter "DeviceID='D:'").FreeSpace / 1GB, 2) }
function FolderMB([string]$path) {
  if (-not (Test-Path -LiteralPath $path)) { return 0 }
  $sum = (Get-ChildItem -LiteralPath $path -Recurse -File -Force -ErrorAction SilentlyContinue | Measure-Object -Property Length -Sum).Sum
  if ($null -eq $sum) { return 0 }
  return [int]($sum / 1MB)
}
function Conditions([string]$when) {
  Log ("{0}: free memory {1} MB; D: free {2} GB; scratch {3} MB; cache {4} MB; project {5} MB" -f $when, (FreeMB), (DiskFreeGB), (FolderMB $S), (FolderMB $Cache), (FolderMB $P))
}
function SamplerStart([string]$csv) {
  Set-Content -LiteralPath $csv -Value 'time,free_mb,editor_mb,lightmass_mb,swarm_mb' -Encoding utf8
  return Start-Job -ScriptBlock {
    param($csv)
    while ($true) {
      $free = [int]((Get-CimInstance Win32_OperatingSystem).FreePhysicalMemory / 1024)
      $e = 0; $l = 0; $s = 0
      foreach ($p in (Get-Process -Name 'UnrealEditor-Cmd', 'UnrealLightmass', 'SwarmAgent' -ErrorAction SilentlyContinue)) {
        $mb = [int]($p.WorkingSet64 / 1MB)
        if ($p.ProcessName -eq 'UnrealEditor-Cmd') { $e += $mb } elseif ($p.ProcessName -eq 'UnrealLightmass') { $l += $mb } else { $s += $mb }
      }
      Add-Content -LiteralPath $csv -Value ("{0},{1},{2},{3},{4}" -f (Get-Date -Format 'HH:mm:ss'), $free, $e, $l, $s) -Encoding utf8
      Start-Sleep -Seconds 1
    }
  } -ArgumentList $csv
}
function SamplerStop($job, [string]$csv) {
  if ($job) { Stop-Job -Job $job -ErrorAction SilentlyContinue; Remove-Job -Job $job -Force -ErrorAction SilentlyContinue }
  $rows = Import-Csv -LiteralPath $csv
  if ($rows.Count -gt 0) {
    $pe = ($rows | Measure-Object -Property editor_mb -Maximum).Maximum
    $pl = ($rows | Measure-Object -Property lightmass_mb -Maximum).Maximum
    $ps = ($rows | Measure-Object -Property swarm_mb -Maximum).Maximum
    $minFree = ($rows | Measure-Object -Property free_mb -Minimum).Minimum
    $peakSum = 0; foreach ($r in $rows) { $t = [int]$r.editor_mb + [int]$r.lightmass_mb + [int]$r.swarm_mb; if ($t -gt $peakSum) { $peakSum = $t } }
    Log ("memory over {0} samples: peak editor {1} MB, peak Lightmass {2} MB, peak Swarm {3} MB, peak of the three together {4} MB, least free {5} MB" -f $rows.Count, $pe, $pl, $ps, $peakSum, $minFree)
  }
}
function KillTree([int]$ppid) {
  foreach ($c in (Get-CimInstance Win32_Process -Filter "ParentProcessId=$ppid" -ErrorAction SilentlyContinue)) { KillTree ([int]$c.ProcessId) }
  Stop-Process -Id $ppid -Force -ErrorAction SilentlyContinue
}
function RunEditor([string[]]$editorArgs, [int]$maxSeconds, [string]$csv, [bool]$killAtMax) {
  Log ("launch: UnrealEditor-Cmd.exe " + ($editorArgs -join ' '))
  $job = SamplerStart $csv
  $t0 = Get-Date
  $p = Start-Process -FilePath $Editor -ArgumentList $editorArgs -PassThru -WindowStyle Minimized
  $timedOut = $false
  while (-not $p.HasExited) {
    if (((Get-Date) - $t0).TotalSeconds -gt $maxSeconds) { $timedOut = $true; break }
    Start-Sleep -Seconds 2
  }
  if ($timedOut) {
    if ($killAtMax) { Log ("ended by the script after {0} s (as planned for a picture run)" -f $maxSeconds) } else { Log ("TIMED OUT after {0} s; stopping the editor and Lightmass" -f $maxSeconds) }
    KillTree $p.Id
    Get-Process -Name 'UnrealLightmass' -ErrorAction SilentlyContinue | Stop-Process -Force -ErrorAction SilentlyContinue
    Start-Sleep -Seconds 3
  }
  $secs = [int]((Get-Date) - $t0).TotalSeconds
  $code = 'ended by script'; if (-not $timedOut) { $code = $p.ExitCode }
  SamplerStop $job $csv
  Log ("editor finished in {0} s, exit {1}" -f $secs, $code)
  return $secs
}
function Grep([string]$file, [string]$pattern, [int]$max) {
  if (-not (Test-Path -LiteralPath $file)) { Log "no file $file"; return }
  $hits = Select-String -LiteralPath $file -Pattern $pattern -SimpleMatch:$false | Select-Object -First $max
  foreach ($h in $hits) { Log ("  {0}: {1}" -f $h.LineNumber, $h.Line.Trim()) }
  Log ("  ({0} shown of pattern '{1}')" -f @($hits).Count, $pattern)
}

$ok = $true
try {
  Conditions 'start'
  if ($Step -eq 'setup' -or $Step -eq 'all') {
    Log '---- setup: the throwaway project from the templates'
    New-Item -ItemType Directory -Force -Path "$P\Config", "$P\Content\Python", "$P\Content\Maps", "$P\Content\Materials" | Out-Null
    Copy-Item -LiteralPath "$H\FiveViews.uproject.template" -Destination $Proj -Force
    Copy-Item -LiteralPath "$H\DefaultEngine.ini.template" -Destination "$P\Config\DefaultEngine.ini" -Force
    Copy-Item -LiteralPath "$H\level_from_world.py" -Destination "$P\Content\Python\level_from_world.py" -Force
    Log "project: $Proj"
    Conditions 'after setup'
  }
  if ($Step -eq 'level' -or $Step -eq 'all') {
    Log "---- level: $Level from the exact world (base $Base, sun $Sun, pilot $Pilot)"
    # the script copied again at every level step, not only at setup (16:29: a level-only run used a stale copy)
    Copy-Item -LiteralPath "$H\level_from_world.py" -Destination "$P\Content\Python\level_from_world.py" -Force
    $env:NEXA_WORLD = "$S\house-495.world.json"
    $env:NEXA_FINISHES = "$Root\backend\assets\knowledge\vocabulary\finishes-v1.json"
    $env:NEXA_LOOK = "$Root\backend\assets\knowledge\vocabulary\look-v1.json"
    $env:NEXA_LEVEL = $Level
    $env:NEXA_LM_BASE = "$Base"
    $env:NEXA_SUN = $Sun
    if ($Pilot) { $env:NEXA_PILOT = '1' } else { $env:NEXA_PILOT = '0' }
    $env:NEXA_REPORT = "$R\level-report.json"
    if ($BakeSunHidden) { $env:NEXA_BAKE_SUN_VISIBLE = '0' } else { $env:NEXA_BAKE_SUN_VISIBLE = '1' }
    $env:NEXA_MOVABLE_SUN = $MovableSun
    $env:NEXA_AO = "$Ao"
    $env:NEXA_TEXTURES = $Textures
    Log ("options: baking sun visible at runtime {0}; movable sun '{1}'; ambient occlusion intensity {2}" -f (-not $BakeSunHidden), $MovableSun, $Ao)
    if (-not $Pilot -and -not (Test-Path -LiteralPath $env:NEXA_WORLD)) { throw "world file missing: $($env:NEXA_WORLD)" }
    $edLog = "$R\editor-level.log"
    $editorArgs = @("`"$Proj`"", '-run=pythonscript', '-script=level_from_world.py', '-unattended', '-nullrhi', '-nosplash', "-abslog=`"$edLog`"", "-UserDir=`"$Cache\userdir`"")
    $null = RunEditor $editorArgs 2400 "$R\memory-level.csv" $false
    if (Test-Path -LiteralPath $env:NEXA_REPORT) {
      $rep = Get-Content -LiteralPath $env:NEXA_REPORT -Raw | ConvertFrom-Json
      Log ("level report: placed {0}, skipped {1}, finish overrides {2}, lightmap texels {3}" -f $rep.placed, @($rep.skipped).Count, $rep.finish_overrides, $rep.lightmap_texels_total)
    } else { Log 'NO level report: the level step failed'; $ok = $false }
    Grep $edLog 'FiveViews:' 40
    Grep $edLog 'Error' 20
    Conditions 'after level'
  }
  if ($Step -eq 'bake' -or $Step -eq 'all') {
    Log "---- bake: $LevelName at $Quality quality (CPU Lightmass through the resave commandlet)"
    $edLog = "$R\editor-bake.log"
    $before = FolderMB "$P\Content\Maps"
    $editorArgs = @("`"$Proj`"", '-run=resavepackages', '-buildlighting', "-quality=$Quality", '-AllowCommandletRendering', '-MapsOnly', "-Map=$LevelName", '-unattended', '-nosplash', "-abslog=`"$edLog`"", "-UserDir=`"$Cache\userdir`"")
    $secs = RunEditor $editorArgs $BakeMaxSeconds "$R\memory-bake.csv" $false
    Log ("bake wall time {0} s" -f $secs)
    Grep $edLog 'Lighting build' 10
    Grep $edLog 'LogStaticLightingSystem' 15
    Grep $edLog 'overlapping|Overlapping|wrapping UVs|lightmap UV' 20
    Grep $edLog 'Error' 20
    Grep $edLog 'Swarm' 10
    foreach ($f in (Get-ChildItem -LiteralPath "$P\Content\Maps" -File -ErrorAction SilentlyContinue)) { Log ("  map file {0}: {1} KB" -f $f.Name, [int]($f.Length / 1KB)) }
    Log ("Maps folder {0} MB before, {1} MB after" -f $before, (FolderMB "$P\Content\Maps"))
    Conditions 'after bake'
  }
  if ($Step -eq 'shots' -or $Step -eq 'all') {
    Log "---- shots: $Level in game mode, baked indirect light on, then off (ShowFlag.GlobalIllumination 0)"
    $shots = "$P\Saved\Screenshots"
    foreach ($variant in @(@{ name = 'gi-on'; cmds = 'r.HighResScreenshotDelay 600, HighResShot 1920x1080' }, @{ name = 'gi-off'; cmds = 'ShowFlag.GlobalIllumination 0, r.HighResScreenshotDelay 600, HighResShot 1920x1080' })) {
      if (Test-Path -LiteralPath $shots) { Remove-Item -LiteralPath $shots -Recurse -Force -ErrorAction SilentlyContinue }
      $edLog = "$R\editor-shot-$($variant.name).log"
      $editorArgs = @("`"$Proj`"", $Level, '-game', '-windowed', '-resx=1920', '-resy=1080', '-RenderOffScreen', '-unattended', '-nosplash', "-ExecCmds=`"$($variant.cmds)`"", "-abslog=`"$edLog`"", "-UserDir=`"$Cache\userdir`"")
      $null = RunEditor $editorArgs $ShotSeconds "$R\memory-shot-$($variant.name).csv" $true
      $png = Get-ChildItem -LiteralPath $shots -Recurse -Filter '*.png' -ErrorAction SilentlyContinue | Select-Object -First 1
      if ($png) { Copy-Item -LiteralPath $png.FullName -Destination "$Pics\$($variant.name).png" -Force; Log ("picture: {0}\{1}.png ({2} KB)" -f $Pics, $variant.name, [int]($png.Length / 1KB)) }
      else { Log ("NO picture for {0}" -f $variant.name); $ok = $false }
      Grep $edLog 'LIGHTING NEEDS|Lighting needs|precomputed|Precomputed' 6
      Grep $edLog 'Error' 10
    }
    Conditions 'after shots'
  }
}
catch {
  $ok = $false
  Log ("FAILED: " + $_.Exception.Message)
  Log ($_.ScriptStackTrace)
}
finally {
  Conditions 'end'
  $status = 'FAILED'; if ($ok) { $status = 'DONE' }
  Log "$status $Tag $Step"
  Set-Content -LiteralPath $marker -Value ("{0} {1} {2} {3}" -f $status, $Tag, $Step, (Get-Date -Format 'yyyy-MM-dd HH:mm:ss')) -Encoding utf8
}
if ($ok) { exit 0 } else { exit 1 }
