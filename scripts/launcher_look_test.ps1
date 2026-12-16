# Pictures of the launcher's screens (the Arcade Launcher look), each from a launcher started for a moment with the
# launcher's own test hooks (no mouse or keyboard of the PC is used). Needs work\gui_a (launcher_online_test.ps1 makes it).
#   powershell -ExecutionPolicy Bypass -File scripts\launcher_look_test.ps1 [-Size 1280x760]
param([string]$Size = '1280x760', [switch]$Play)
$ErrorActionPreference = 'Stop'
$base = Split-Path -Parent $PSScriptRoot
$dir = "$base\work\look"; $empty = "$base\work\look_empty"
foreach ($d in $dir, $empty) {
    New-Item -ItemType Directory -Force -Path $d | Out-Null
    Copy-Item "$base\neogeo-launcher\build\cmake\neogeo-launcher.exe" "$d\neogeo-launcher.exe" -Force
    Copy-Item "$base\work\gui_a\SDL2.dll" $d -Force
    if (-not (Test-Path "$d\fonts")) { Copy-Item "$base\work\gui_a\fonts" $d -Recurse }
}
if (-not (Test-Path "$dir\user")) { Copy-Item "$base\work\gui_a\user" $dir -Recurse }
if (-not (Test-Path "$dir\shaders")) { Copy-Item "$base\work\gui_a\shaders" $dir -Recurse }
New-Item -ItemType Directory -Force -Path "$empty\user" | Out-Null
$ini = "$dir\user\config\neogeo-launcher\launcher.ini"
$t = (Get-Content $ini) | Where-Object { $_ -notmatch '^rom_dir=' }
$playDir = ($base -replace '\\', '/') + '/play'
Set-Content -Path $ini -Value (@('rom_dir=D:/Neo', "rom_dir=$playDir") + $t) -Encoding ascii
Add-Type -AssemblyName System.Drawing
function Shot([string]$d, [string]$name, [hashtable]$vars, [int]$wait = 9) {
    $bmp = "$d\$name.bmp"; Remove-Item $bmp -ErrorAction SilentlyContinue
    $vars['NGL_GUI_SIZE'] = $Size
    $vars['NGL_GUI_NO_MOUSE'] = '1'   # the PC's own mouse must not click in the test window
    foreach ($k in $vars.Keys) { Set-Item -Path "env:$k" -Value $vars[$k] }
    try { $p = Start-Process -FilePath "$d\neogeo-launcher.exe" -WorkingDirectory $d -PassThru }
    finally { foreach ($k in $vars.Keys) { Remove-Item -Path "env:$k" -ErrorAction SilentlyContinue } }
    if (-not $p.WaitForExit($wait * 1000)) { Stop-Process -Id $p.Id -Force; "$name : the launcher did not end by itself (stopped)" }
    if (Test-Path $bmp) {
        $i = [System.Drawing.Image]::FromFile($bmp); $i.Save("$d\$name.png", [System.Drawing.Imaging.ImageFormat]::Png); $i.Dispose()
        Remove-Item $bmp; "$name : $d\$name.png"
    } else { "$name : NO PICTURE" }
}
if ($Play) {   # a game for 35 seconds, so that it leaves its last screen for the home screen (made-up controls)
    $pic = "$dir\user\cache\neogeo-launcher\pictures"; New-Item -ItemType Directory -Force -Path $pic | Out-Null
    $env:ARCADE_LAST_PICTURE = "$pic\kof97.bmp"
    $g = Start-Process -FilePath "$dir\neogeo-launcher.exe" -WorkingDirectory $dir -PassThru -ArgumentList 'D:/Neo/kof97.zip', '--recomp', "$base/work/kof97/game.so", '--scale', '2'
    Remove-Item env:ARCADE_LAST_PICTURE
    if (-not $g.WaitForExit(24000)) { Stop-Process -Id $g.Id -Force }
    "last screen kept: $(Test-Path "$pic\kof97.bmp")"
}
function Set-Ini([string]$key, [string]$value) {
    $l = (Get-Content $ini) | Where-Object { $_ -notmatch "^$key=" }
    Set-Content -Path $ini -Value ($l + "$key=$value") -Encoding ascii
}
Set-Ini 'theme' '0'; Set-Ini 'covers' '0'
Shot $dir 'home' @{ NGL_GUI_SHOT = "$dir\home.bmp@8000" } 16          # (the covers are fetched meanwhile, the first time)
Shot $dir 'settings' @{ NGL_GUI_KEYS_LATER = '1200:k;1500:bbbbbe;1900:bb'; NGL_GUI_SHOT = "$dir\settings.bmp@3200" }
Shot $dir 'join' @{ NGL_GUI_TEST_ONLINE_JOIN = '1'; ARCADERECOMP_ONLINE_SERVICE = 'http://127.0.0.1:8787'; NGL_GUI_SHOT = "$dir\join.bmp@2500" }
Shot $dir 'options' @{ NGL_GUI_KEYS_LATER = '1500:j'; NGL_GUI_SHOT = "$dir\options.bmp@3000" }
Set-Ini 'covers' '1'
Shot $dir 'home_screens' @{ NGL_GUI_SHOT = "$dir\home_screens.bmp@3500" }
Set-Ini 'theme' '1'; Set-Ini 'covers' '0'
Shot $dir 'home_light' @{ NGL_GUI_KEYS_LATER = '1500:d'; NGL_GUI_SHOT = "$dir\home_light.bmp@3500" }
Shot $dir 'settings_light' @{ NGL_GUI_KEYS_LATER = '1200:k;1500:bbbbbe;1900:bb'; NGL_GUI_SHOT = "$dir\settings_light.bmp@3200" }
Set-Ini 'theme' '0'
Shot $empty 'empty' @{ NGL_GUI_SHOT = "$empty\empty.bmp@2500"; NGL_NO_COVERS = '1' }
