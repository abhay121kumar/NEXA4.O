# One real `nexa understand` with the local 7B, to prove where the product now writes its logs:
#   logs\model\nexa-llama-server.log          the runtime's own output
#   logs\runs\<stamp>\transcripts\*.json      every request and raw response
#   logs\cli\understand-check.log             this run's console output
# Visible, self-closing window; the marker is written in finally.
$ErrorActionPreference = 'Continue'
$Root = 'D:\personal project\NEXA-4\nexa4d'
$LogDir = "$Root\third_party\ai_agent_debugging\logs\cli"
New-Item -ItemType Directory -Force -Path $LogDir, "$Root\third_party\ai_agent_debugging\scratch\slice" | Out-Null
$Log  = "$LogDir\understand-check.log"
$Mark = "$LogDir\understand-check.done"
if (Test-Path $Mark) { Remove-Item $Mark -Force }
$host.UI.RawUI.WindowTitle = 'NEXA: one understand run (log-path check)'
$env:TMP = "$Root\builds\ue\tmp"; $env:TEMP = $env:TMP
$env:NEXA_KNOWLEDGE_PACK = 'none'
$code = -1
try {
  Set-Content -Path $Log -Value "understand check $(Get-Date -Format 'yyyy-MM-dd HH:mm:ss')" -Encoding utf8
  $exe = "$Root\builds\windows-x64\release\bin\nexa.exe"
  $p = Start-Process -FilePath $exe -ArgumentList 'understand','"Make a wooden stool with four legs."',"`"$Root\third_party\ai_agent_debugging\scratch\slice\stool-live-understanding.json`"" -Wait -PassThru -NoNewWindow -RedirectStandardOutput "$Log.out" -RedirectStandardError "$Log.err" -WorkingDirectory $Root
  $code = $p.ExitCode
  if (Test-Path "$Log.out") { Get-Content "$Log.out" | Add-Content -Path $Log -Encoding utf8 }
  if (Test-Path "$Log.err") { Get-Content "$Log.err" | Add-Content -Path $Log -Encoding utf8 }
} catch {
  Add-Content -Path $Log -Value "HARNESS ERROR: $_" -Encoding utf8
} finally {
  Add-Content -Path $Log -Value "EXIT $code" -Encoding utf8
  Set-Content -Path $Mark -Value "exit=$code  $(Get-Date -Format 'yyyy-MM-dd HH:mm:ss')" -Encoding utf8
}
