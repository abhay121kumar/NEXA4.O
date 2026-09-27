$ErrorActionPreference = 'Stop'
$Root = 'D:\personal project\NEXA-4\nexa4d'
Set-Location -LiteralPath $Root
$Evidence = Join-Path $Root ('builds\bridge-review-20260919\cli-' + (Get-Date -Format 'yyyyMMdd-HHmmss'))
New-Item -ItemType Directory -Path $Evidence | Out-Null
$env:TEMP = $Evidence; $env:TMP = $Evidence
$Exe = Join-Path $Root 'builds\windows-x64\release\bin\nexa.exe'
$World = Join-Path $Evidence 'world.json'
$Exit = 1
Start-Transcript -Path (Join-Path $Evidence 'verification.log')
try {
  & $Exe build tests/fixtures/understanding/complete-envelope-bridge.json $World
  if ($LASTEXITCODE -ne 0 -or -not (Test-Path -LiteralPath $World)) { throw 'Complete authored fixture did not build' }
  $Before = (Get-FileHash -LiteralPath $World -Algorithm SHA256).Hash
  & $Exe build tests/fixtures/knowledge/home-understanding-3b-20260912.json $World
  if ($LASTEXITCODE -ne 1) { throw 'Incomplete real understanding was not rejected' }
  $After = (Get-FileHash -LiteralPath $World -Algorithm SHA256).Hash
  if ($Before -ne $After) { throw 'Rejected proposal overwrote the existing world' }
  Write-Host "PASS: authored plan builds; incomplete saved model answer refuses; world SHA256 unchanged: $After"
  $Exit = 0
} catch { Write-Host $_ }
finally {
  Write-Host "CLI BRIDGE VERIFICATION COMPLETE: exit=$Exit"
  Stop-Transcript
  Set-Content -LiteralPath (Join-Path $Evidence 'COMPLETE.txt') -Value $Exit
  [Console]::Beep(800,250)
}
exit $Exit
