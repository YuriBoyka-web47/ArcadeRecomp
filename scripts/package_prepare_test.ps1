# The package as a friend gets it: the zip unpacked into an empty folder, the launcher started, Play pressed on the
# first game (by the launcher's own test hook), and the wait for the game to be prepared (translated) there.
# This is the check that was missing when the program was renamed arcade-launcher.exe and preparing broke.
#   powershell -ExecutionPolicy Bypass -File scripts\package_prepare_test.ps1 [-Zip share\ArcadeLauncher-<date>.zip] [-Games D:/Neo]
param([string]$Zip = '', [string]$Games = 'D:/Neo', [int]$MaxSeconds = 300)
$ErrorActionPreference = 'Stop'
$base = Split-Path -Parent $PSScriptRoot
if (-not $Zip) { $Zip = (Get-ChildItem "$base\share\ArcadeLauncher-*.zip" | Sort-Object LastWriteTime | Select-Object -Last 1).FullName }
$t = "$base\work\pkgtest"
if (Test-Path $t) { Remove-Item $t -Recurse -Force }
Expand-Archive -LiteralPath $Zip -DestinationPath $t
$d = "$t\ArcadeLauncher"
"unpacked: $((Get-ChildItem $d -Recurse -File).Count) files; programs: $((Get-ChildItem $d -Filter *.exe).Name -join ', ')"
New-Item -ItemType Directory -Force -Path "$d\user\config\neogeo-launcher" | Out-Null
Set-Content -Path "$d\user\config\neogeo-launcher\launcher.ini" -Value @("rom_dir=$Games", 'covers=1') -Encoding ascii
$env:NGL_GUI_NO_MOUSE = '1'; $env:NGL_GUI_SIZE = '1000x640'; $env:NGL_NO_COVERS = '1'; $env:NGL_GUI_KEYS_LATER = '7000:e'
$sw = [Diagnostics.Stopwatch]::StartNew()
$p = Start-Process -FilePath "$d\arcade-launcher.exe" -WorkingDirectory $d -PassThru
Remove-Item env:NGL_GUI_NO_MOUSE, env:NGL_GUI_SIZE, env:NGL_NO_COVERS, env:NGL_GUI_KEYS_LATER
$lib = $null
while ($sw.Elapsed.TotalSeconds -lt $MaxSeconds -and -not $p.HasExited) {
    Start-Sleep -Milliseconds 500
    $lib = Get-ChildItem "$d\user\cache\neogeo-launcher\recomp" -Recurse -Filter game.so -ErrorAction SilentlyContinue | Select-Object -First 1
    if ($lib) { break }
    $err = Get-ChildItem "$d\user\cache\neogeo-launcher\recomp" -Recurse -Filter recomp.log -ErrorAction SilentlyContinue | Where-Object { (Get-Content $_.FullName -Raw) -match 'Traceback|Error' } | Select-Object -First 1
    if ($err -and $sw.Elapsed.TotalSeconds -gt 20) { break }
}
$secs = [int]$sw.Elapsed.TotalSeconds
if ($lib) { Start-Sleep -Seconds 6 }      # (the game starts by itself after it is prepared)
$kids = @(Get-CimInstance Win32_Process | Where-Object { $_.ParentProcessId -eq $p.Id })
$played = @($kids | Where-Object { $_.Name -eq 'arcade-launcher.exe' }).Count
foreach ($k in $kids) { Stop-Process -Id $k.ProcessId -Force -ErrorAction SilentlyContinue }
if (-not $p.HasExited) { Stop-Process -Id $p.Id -Force -ErrorAction SilentlyContinue }
if ($lib) { "PASSED: the game was prepared in the unpacked package after $secs s ($([int]($lib.Length / 1MB)) MB); the game was started by the launcher: $(if ($played) { 'yes' } else { 'not seen' })" }
else {
    "FAILED: no prepared game after $secs s"
    Get-ChildItem "$d\user\cache\neogeo-launcher" -Recurse -Include launcher.log, recomp.log -ErrorAction SilentlyContinue | ForEach-Object { "--- $($_.Name)"; Get-Content $_.FullName -Tail 12 }
}
Start-Sleep -Seconds 1
Remove-Item $t -Recurse -Force -ErrorAction SilentlyContinue     # (holds prepared game code: never kept, never shared)
