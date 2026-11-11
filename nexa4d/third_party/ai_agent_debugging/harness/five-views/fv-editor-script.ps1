# fv-editor-script.ps1 - run one of this folder's editor-side Python scripts in the throwaway project's editor
# (command line, unattended, no window), with the environment the script reads, its log kept, the editor's memory
# sampled each second, and a marker written in `finally`. Used for the catalogue (E3), the textured level (E3), the
# bricks (E5) and any further level variant.
#   powershell -File fv-editor-script.ps1 -Script catalogue_materials.py -Tag e3-catalogue -Env @{ NEXA_X = '...' } [-NullRhi]
param(
  [Parameter(Mandatory = $true)][string]$Script,
  [Parameter(Mandatory = $true)][string]$Tag,
  [hashtable]$Vars = @{},
  [switch]$NullRhi,
  [int]$MaxSeconds = 3600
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
$R = "$S\results\$Tag"
$log = "$R\run.log"
$marker = "$R\run.done"
$host.UI.RawUI.WindowTitle = "NEXA five-views editor script: $Tag"
New-Item -ItemType Directory -Force -Path $R, "$P\Content\Python", "$Cache\DDC", "$Cache\Zen\Data", "$Cache\tmp", "$Cache\profile\LocalAppData", "$Cache\profile\AppData" | Out-Null
if (Test-Path -LiteralPath $marker) { Remove-Item -LiteralPath $marker -Force }
Set-Content -LiteralPath $log -Value '' -Encoding utf8
function Log([string]$m) { $line = "[$(Get-Date -Format 'HH:mm:ss')] $m"; Write-Host $line; Add-Content -LiteralPath $log -Value $line -Encoding utf8 }
${env:UE-LocalDataCachePath} = "$Cache\DDC"; ${env:UE-SharedDataCachePath} = 'None'
$env:TMP = "$Cache\tmp"; $env:TEMP = "$Cache\tmp"
$env:LOCALAPPDATA = "$Cache\profile\LocalAppData"; $env:APPDATA = "$Cache\profile\AppData"
function FreeMB { return [int]((Get-CimInstance Win32_OperatingSystem).FreePhysicalMemory / 1024) }
$ok = $true
$job = $null
try {
  # the script is copied into the project so the commandlet can name it bare (a path with a space is cut at the space)
  Copy-Item -LiteralPath "$H\$Script" -Destination "$P\Content\Python\$Script" -Force
  foreach ($k in $Vars.Keys) { Set-Item -Path "env:$k" -Value ([string]$Vars[$k]); Log ("env {0} = {1}" -f $k, $Vars[$k]) }
  $edLog = "$R\editor.log"
  $editorArgs = @("`"$Proj`"", '-run=pythonscript', "-script=$Script", '-unattended', '-nosplash', "-abslog=`"$edLog`"", "-UserDir=`"$Cache\userdir`"")
  if ($NullRhi) { $editorArgs += '-nullrhi' }
  Log ("launch: UnrealEditor-Cmd.exe " + ($editorArgs -join ' ') + "; free memory " + (FreeMB) + " MB")
  $csv = "$R\memory.csv"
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
    if (((Get-Date) - $t0).TotalSeconds -gt $MaxSeconds) { break }
    Start-Sleep -Seconds 2
  }
  if (-not $p.HasExited) { Log "TIMED OUT after $MaxSeconds s"; Stop-Process -Id $p.Id -Force -ErrorAction SilentlyContinue; $ok = $false }
  else { Log ("editor finished in {0} s, exit {1}" -f [int](((Get-Date) - $t0).TotalSeconds), $p.ExitCode); if ($p.ExitCode -ne 0) { $ok = $false } }
  Stop-Job -Job $job -ErrorAction SilentlyContinue; Remove-Job -Job $job -Force -ErrorAction SilentlyContinue; $job = $null
  $rows = Import-Csv -LiteralPath $csv
  if ($rows.Count -gt 0) { Log ("memory: peak {0} MB over {1} samples; least free {2} MB" -f ($rows | Measure-Object -Property editor_mb -Maximum).Maximum, $rows.Count, ($rows | Measure-Object -Property free_mb -Minimum).Minimum) }
  foreach ($pat in @('LogPython: FiveViews', 'LogPython: Error', 'Python script executed')) {
    $hits = Select-String -LiteralPath $edLog -Pattern $pat | Select-Object -First 60
    foreach ($h in $hits) { $t = $h.Line.Trim(); Log ("  {0}: {1}" -f $h.LineNumber, $t.Substring(0, [Math]::Min(220, $t.Length))) }
  }
}
catch { $ok = $false; Log ("FAILED: " + $_.Exception.Message); Log ($_.ScriptStackTrace) }
finally {
  if ($job) { Stop-Job -Job $job -ErrorAction SilentlyContinue; Remove-Job -Job $job -Force -ErrorAction SilentlyContinue }
  $status = 'FAILED'; if ($ok) { $status = 'DONE' }
  Log ("{0} {1}; free memory {2} MB" -f $status, $Tag, (FreeMB))
  Set-Content -LiteralPath $marker -Value ("{0} {1} {2}" -f $status, $Tag, (Get-Date -Format 'yyyy-MM-dd HH:mm:ss')) -Encoding utf8
}
if ($ok) { exit 0 } else { exit 1 }
