# Puts our own match service online (Cloudflare's free plan), so that the launcher has short codes (K7Q-M2X) and players
# on different networks meet. Once only. Start it with "SET UP ONLINE.bat".
$ErrorActionPreference = 'Stop'
Set-Location -LiteralPath $PSScriptRoot
$base = Split-Path $PSScriptRoot
$env:WRANGLER_SEND_METRICS = 'false'; $env:WRANGLER_HIDE_BANNER = 'true'
if (!(Get-Command npx -ErrorAction SilentlyContinue)) { Write-Host 'Node.js is needed first: https://nodejs.org'; exit 1 }
Write-Host ''
Write-Host '1 of 3  Sign in to Cloudflare. A page opens in your browser: sign in (or make a free account) and press Allow.'
& npx --yes wrangler@4 login
if ($LASTEXITCODE) { Write-Host 'Not signed in. Run this again when you are ready.'; exit 1 }
Write-Host ''
Write-Host '2 of 3  Putting the match service online. If it asks for a workers.dev name, type any short name.'
$out = Join-Path $env:TEMP 'arcade_online_deploy.json'
Remove-Item -LiteralPath $out -ErrorAction SilentlyContinue
$env:WRANGLER_OUTPUT_FILE_PATH = $out
& npx --yes wrangler@4 deploy
$failed = $LASTEXITCODE
Remove-Item env:WRANGLER_OUTPUT_FILE_PATH
$url = $null
if (!$failed -and (Test-Path -LiteralPath $out)) {
    foreach ($l in Get-Content -LiteralPath $out) { $o = $l | ConvertFrom-Json; if ($o.type -eq 'deploy') { $url = @($o.targets) -match '^https://' | Select-Object -First 1 } }
}
if (!$url) { Write-Host 'The service is not online yet (see the lines above). Run this again.'; exit 1 }
Write-Host ''
Write-Host "3 of 3  Checking $url"
$ok = $false
foreach ($i in 1..24) {   # (a new address takes a minute or two to work)
    try { Invoke-WebRequest -Uri "$url/v1/code/ZZZZZZ" -UseBasicParsing -TimeoutSec 8 | Out-Null } catch {
        if ($_.Exception.Response -and [int]$_.Exception.Response.StatusCode -eq 404 -and $_.Exception.Response.ContentType -like '*json*') { $ok = $true; break }
    }
    Start-Sleep -Seconds 5
}
if (!$ok) { Write-Host 'It is online but does not answer yet. Wait a few minutes and run this again.'; exit 1 }
foreach ($d in "$base\share_files", "$base\play", "$base\share\ArcadeLauncher") {
    if (Test-Path -LiteralPath $d) { [IO.File]::WriteAllText("$d\online_service.txt", "$url`r`n"); Write-Host "  written: $d\online_service.txt" }
}
Write-Host ''
Write-Host 'DONE. Short codes work in your launcher now (an open launcher notices by itself).'
Write-Host 'Friends need the file online_service.txt too: beside their arcade-launcher.exe, or a new zip made after this.'
