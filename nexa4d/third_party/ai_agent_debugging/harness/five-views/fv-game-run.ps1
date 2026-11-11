# fv-game-run.ps1 - one game-mode run of a level of the throwaway project, measured: frame times captured by the
# engine's own CSV profiler for a fixed number of frames, one high-resolution picture, the memory of the process each
# second, the engine's log kept. Used by E4 (SSAO and shadows), E5 (bricks), E6 (stills), E7 (lighting scenarios).
#
#   powershell -File fv-game-run.ps1 -Level /Game/Maps/House495_r128_evening -Tag e4-ao0 [-Exec "r.AmbientOcclusionLevels 2"]
#               [-Frames 300] [-Seconds 120] [-Shot 1920x1080] [-Width 1920 -Height 1080]
#
# Writes under third_party/ai_agent_debugging/scratch/five-views/results/<Tag>/ (log, memory CSV, the profiler CSV,
# a summary) and the picture under third_party/ai_agent_debugging/pictures/five-views/<Tag>/. Marker in `finally`.
param(
  [Parameter(Mandatory = $true)][string]$Level,
  [Parameter(Mandatory = $true)][string]$Tag,
  [string]$Exec = '',
  [int]$Frames = 300,
  [int]$Seconds = 150,
  [string]$Shot = '1920x1080',
  [int]$Width = 1920,
  [int]$Height = 1080,
  [int]$ShotDelayFrames = 150
)
$ErrorActionPreference = 'Continue'
$Root = 'D:\personal project\NEXA-4\nexa4d'
$UE = 'E:\dekstop application\software\UE_5.8'
$Editor = "$UE\Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
$S = "$Root\third_party\ai_agent_debugging\scratch\five-views"
$P = "$S\FiveViews"
$Proj = "$P\FiveViews.uproject"
$Cache = "$S\ue-cache"
$R = "$S\results\$Tag"
$Pics = "$Root\third_party\ai_agent_debugging\pictures\five-views\$Tag"
$log = "$R\run.log"
$marker = "$R\run.done"
$host.UI.RawUI.WindowTitle = "NEXA five-views run: $Tag"
New-Item -ItemType Directory -Force -Path $R, $Pics, "$Cache\DDC", "$Cache\Zen\Data", "$Cache\tmp", "$Cache\profile\LocalAppData", "$Cache\profile\AppData" | Out-Null
if (Test-Path -LiteralPath $marker) { Remove-Item -LiteralPath $marker -Force }
Set-Content -LiteralPath $log -Value '' -Encoding utf8
function Log([string]$m) { $line = "[$(Get-Date -Format 'HH:mm:ss')] $m"; Write-Host $line; Add-Content -LiteralPath $log -Value $line -Encoding utf8 }
${env:UE-LocalDataCachePath} = "$Cache\DDC"; ${env:UE-SharedDataCachePath} = 'None'
$env:TMP = "$Cache\tmp"; $env:TEMP = "$Cache\tmp"
$env:LOCALAPPDATA = "$Cache\profile\LocalAppData"; $env:APPDATA = "$Cache\profile\AppData"
function FreeMB { return [int]((Get-CimInstance Win32_OperatingSystem).FreePhysicalMemory / 1024) }

$ok = $true
$job = $null
$csv = "$R\memory.csv"
try {
  Log ("start: level {0}; exec '{1}'; frames {2}; free memory {3} MB" -f $Level, $Exec, $Frames, (FreeMB))
  # the engine writes a -game run's screenshots and profiler CSVs under its USER directory (17:12: found under
  # C:\Users\...\UnrealEngine\5.8\Saved), so that directory is pinned with -UserDir to this experiment's cache on D: and
  # both places are searched
  $shots = "$Cache\userdir\Saved\Screenshots"
  $prof = "$Cache\userdir\Saved\Profiling\CSV"
  foreach ($d in @("$P\Saved\Screenshots", "$P\Saved\Profiling\CSV")) { if (Test-Path -LiteralPath $d) { Remove-Item -LiteralPath $d -Recurse -Force -ErrorAction SilentlyContinue } }
  if (Test-Path -LiteralPath $shots) { Remove-Item -LiteralPath $shots -Recurse -Force -ErrorAction SilentlyContinue }
  if (Test-Path -LiteralPath $prof) { Remove-Item -LiteralPath $prof -Recurse -Force -ErrorAction SilentlyContinue }
  $cmds = "r.HighResScreenshotDelay $ShotDelayFrames, HighResShot $Shot"
  if ($Exec) { $cmds = "$Exec, $cmds" }
  $edLog = "$R\editor.log"
  $editorArgs = @("`"$Proj`"", $Level, '-game', '-windowed', "-resx=$Width", "-resy=$Height", '-RenderOffScreen', '-unattended', '-nosplash', "-csvCaptureFrames=$Frames", "-ExecCmds=`"$cmds`"", "-abslog=`"$edLog`"", "-UserDir=`"$Cache\userdir`"")
  Log ("launch: UnrealEditor-Cmd.exe " + ($editorArgs -join ' '))
  Set-Content -LiteralPath $csv -Value 'time,free_mb,editor_mb' -Encoding utf8
  $job = Start-Job -ScriptBlock {
    param($csv)
    while ($true) {
      $free = [int]((Get-CimInstance Win32_OperatingSystem).FreePhysicalMemory / 1024)
      $e = 0
      foreach ($p in (Get-Process -Name 'UnrealEditor-Cmd' -ErrorAction SilentlyContinue)) { $e += [int]($p.WorkingSet64 / 1MB) }
      Add-Content -LiteralPath $csv -Value ("{0},{1},{2}" -f (Get-Date -Format 'HH:mm:ss'), $free, $e) -Encoding utf8
      Start-Sleep -Seconds 1
    }
  } -ArgumentList $csv
  $t0 = Get-Date
  $p = Start-Process -FilePath $Editor -ArgumentList $editorArgs -PassThru -WindowStyle Minimized
  while (-not $p.HasExited) {
    if (((Get-Date) - $t0).TotalSeconds -gt $Seconds) { break }
    Start-Sleep -Seconds 2
  }
  if (-not $p.HasExited) {
    Log ("ended by the script after {0} s (the run has no exit of its own)" -f $Seconds)
    Stop-Process -Id $p.Id -Force -ErrorAction SilentlyContinue
    Start-Sleep -Seconds 3
  } else { Log ("the run ended by itself after {0} s, exit {1}" -f [int](((Get-Date) - $t0).TotalSeconds), $p.ExitCode) }
  Stop-Job -Job $job -ErrorAction SilentlyContinue; Remove-Job -Job $job -Force -ErrorAction SilentlyContinue; $job = $null
  $rows = Import-Csv -LiteralPath $csv
  if ($rows.Count -gt 0) { Log ("memory: peak {0} MB over {1} samples; least free {2} MB" -f ($rows | Measure-Object -Property editor_mb -Maximum).Maximum, $rows.Count, ($rows | Measure-Object -Property free_mb -Minimum).Minimum) }
  # the picture
  $png = Get-ChildItem -LiteralPath $shots -Recurse -Filter '*.png' -ErrorAction SilentlyContinue | Select-Object -First 1
  if ($png) { Copy-Item -LiteralPath $png.FullName -Destination "$Pics\$Tag.png" -Force; Log ("picture: {0}\{1}.png ({2} KB)" -f $Pics, $Tag, [int]($png.Length / 1KB)) }
  else { Log 'NO picture'; $ok = $false }
  # the profiler's CSV: average and worst frame time over the captured frames
  $pc = Get-ChildItem -LiteralPath $prof -Recurse -Filter '*.csv' -ErrorAction SilentlyContinue | Select-Object -First 1
  if ($pc) {
    Copy-Item -LiteralPath $pc.FullName -Destination "$R\frames.csv" -Force
    $head = (Get-Content -LiteralPath $pc.FullName -TotalCount 1) -split ','
    $idx = [array]::IndexOf($head, 'FrameTime')
    if ($idx -lt 0) { $idx = [array]::IndexOf($head, 'FrameTime/Total') }
    if ($idx -ge 0) {
      $vals = @()
      # the profiler's CSV holds the captured frames, then rows of zeros and event rows (17:28: 902 rows for 300 frames);
      # only a frame with a time counts
      foreach ($line in (Get-Content -LiteralPath $pc.FullName | Select-Object -Skip 1)) { $f = $line -split ','; if ($f.Count -gt $idx -and $f[$idx] -match '^[0-9.]+$' -and [double]$f[$idx] -gt 0) { $vals += [double]$f[$idx] } }
      # the capture begins at boot, so the first half holds the loading and shader stalls (17:19: one frame of 12 s);
      # the steady state is the second half
      $all = $vals.Count
      if ($vals.Count -gt 100) { $vals = $vals[[int]($vals.Count / 2)..($vals.Count - 1)] }
      Log ("frames captured {0}; the steady-state statistics below are over the last {1}" -f $all, $vals.Count)
      if ($vals.Count -gt 0) {
        $sorted = $vals | Sort-Object
        $avg = ($vals | Measure-Object -Average).Average
        $p95 = $sorted[[int][math]::Floor(0.95 * ($sorted.Count - 1))]
        Log ("frame time over {0} frames: average {1:n2} ms ({2:n1} fps), 95th percentile {3:n2} ms, worst {4:n2} ms; column '{5}'" -f $vals.Count, $avg, (1000.0 / $avg), $p95, $sorted[-1], $head[$idx])
      } else { Log 'profiler CSV held no frame times'; $ok = $false }
    } else { Log ("profiler CSV has no FrameTime column; columns: " + (($head | Select-Object -First 12) -join ' | ')); $ok = $false }
  } else { Log 'NO profiler CSV (the capture did not finish inside the run)'; $ok = $false }
  foreach ($pat in @('Error', 'LIGHTING NEEDS', 'Warning: .*shadow', 'Texture pool|streaming pool|Over budget')) {
    $hits = Select-String -LiteralPath $edLog -Pattern $pat | Select-Object -First 6
    foreach ($h in $hits) { Log ("  {0}: {1}" -f $h.LineNumber, $h.Line.Trim().Substring(0, [Math]::Min(200, $h.Line.Trim().Length))) }
  }
}
catch { $ok = $false; Log ("FAILED: " + $_.Exception.Message); Log ($_.ScriptStackTrace) }
finally {
  if ($job) { Stop-Job -Job $job -ErrorAction SilentlyContinue; Remove-Job -Job $job -Force -ErrorAction SilentlyContinue }
  Log ("end: free memory {0} MB" -f (FreeMB))
  $status = 'FAILED'; if ($ok) { $status = 'DONE' }
  Log "$status $Tag"
  Set-Content -LiteralPath $marker -Value ("{0} {1} {2}" -f $status, $Tag, (Get-Date -Format 'yyyy-MM-dd HH:mm:ss')) -Encoding utf8
}
if ($ok) { exit 0 } else { exit 1 }
