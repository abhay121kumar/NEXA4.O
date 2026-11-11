# fv-queue.ps1 - run this folder's experiment scripts one after another, each to its end, so the engine is never run
# twice at once (every measurement wants the machine to itself). A line of the list is one script with its arguments;
# a failed line is logged and the queue goes on. The queue's own log and marker: scratch/five-views/results/queue/.
#   powershell -File fv-queue.ps1 -List <queue.txt>
param([Parameter(Mandatory = $true)][string]$List)
$ErrorActionPreference = 'Continue'
$Root = 'D:\personal project\NEXA-4\nexa4d'
$H = "$Root\third_party\ai_agent_debugging\harness\five-views"
$Q = "$Root\third_party\ai_agent_debugging\scratch\five-views\results\queue"
New-Item -ItemType Directory -Force -Path $Q | Out-Null
$log = "$Q\queue.log"
$marker = "$Q\queue.done"
if (Test-Path -LiteralPath $marker) { Remove-Item -LiteralPath $marker -Force }
Set-Content -LiteralPath $log -Value '' -Encoding utf8
function Log([string]$m) { $line = "[$(Get-Date -Format 'HH:mm:ss')] $m"; Write-Host $line; Add-Content -LiteralPath $log -Value $line -Encoding utf8 }
$host.UI.RawUI.WindowTitle = 'NEXA five-views queue'
$lines = Get-Content -LiteralPath $List | Where-Object { $_.Trim() -ne '' -and -not $_.Trim().StartsWith('#') }
Log ("queue of {0} lines from {1}" -f @($lines).Count, $List)
$i = 0
try {
  foreach ($line in $lines) {
    $i++
    $parts = $line.Trim() -split '\s+', 2
    $script = $parts[0]; $rest = ''; if ($parts.Count -gt 1) { $rest = $parts[1] }
    $free = [int]((Get-CimInstance Win32_OperatingSystem).FreePhysicalMemory / 1024)
    $disk = [math]::Round((Get-CimInstance Win32_LogicalDisk -Filter "DeviceID='D:'").FreeSpace / 1GB, 2)
    if ($disk -lt 5.0) { Log ("STOP: D: has {0} GB free, under the 5 GB reserve; line {1} not run" -f $disk, $i); break }
    Log ("---- {0}/{1}: {2} {3}   (free memory {4} MB, D: {5} GB)" -f $i, @($lines).Count, $script, $rest, $free, $disk)
    $t0 = Get-Date
    # the line is run as a command, not as -File arguments, so a hashtable literal (-Vars @{ ... }) is parsed; the
    # queue file therefore uses single quotes inside a line, never double quotes
    $command = "& '$H\$script' $rest"
    $p = Start-Process -FilePath 'powershell.exe' -ArgumentList @('-NoProfile', '-ExecutionPolicy', 'Bypass', '-Command', "`"$command`"") -PassThru -Wait -WindowStyle Minimized
    Log ("     ended in {0} s, exit {1}" -f [int](((Get-Date) - $t0).TotalSeconds), $p.ExitCode)
  }
}
finally {
  Log 'QUEUE DONE'
  Set-Content -LiteralPath $marker -Value ("DONE {0}" -f (Get-Date -Format 'yyyy-MM-dd HH:mm:ss')) -Encoding utf8
}
