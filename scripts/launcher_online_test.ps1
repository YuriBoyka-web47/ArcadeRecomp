# Online play from the launcher, on this PC: two copies of the launcher, one hosts and one joins, with the
# connection codes passed over the clipboard as two players would pass them in a chat. Keys are "pressed" by the
# launcher's own test hooks (no mouse, no keyboard). Both games play with made-up controls; their output is checked.
#   powershell -File scripts\launcher_online_test.ps1 [-Game kof97.zip] [-Seconds 60] [-Cps]
# -Cps: the game is a CPS game program in <copy>\cps (see README). The clipboard's text is put back at the end.
param([string]$Game = 'kof97.zip', [int]$Seconds = 60, [switch]$Cps, [switch]$Service, [string]$GameArgs = '--net-auto 11',
      [int]$HostShot = 0, [int]$JoinShot = 0, [string]$LibFrom = 'work\kof97', [string]$LibId = 'a074c03d')
$ErrorActionPreference = 'Stop'
$base = 'D:\Dev\Projects\ArcadeRecomp'
$share = @("$base\share\ArcadeLauncher", "$base\work\look") | Where-Object { Test-Path -LiteralPath "$_\SDL2.dll" } | Select-Object -First 1
$exe = "$base\neogeo-launcher\build\cmake\neogeo-launcher.exe"
$clipBefore = try { Get-Clipboard -Raw } catch { $null }

$dirs = @{}
foreach ($n in 'a', 'b') {
    $d = "$base\work\gui_$n"
    if (Test-Path -LiteralPath $d) { Remove-Item -LiteralPath $d -Recurse -Force }
    New-Item -ItemType Directory -Path $d | Out-Null
    Copy-Item -LiteralPath $exe, "$share\SDL2.dll" -Destination $d
    Copy-Item -LiteralPath "$share\fonts", "$share\shaders" -Destination $d -Recurse
    Copy-Item -LiteralPath "$base\play\user" -Destination "$d\user" -Recurse
    # (the game's translated code, made earlier on this PC: stays under work\, never shared)
    $lib = "$d\user\cache\neogeo-launcher\recomp\$LibId"
    New-Item -ItemType Directory -Path $lib -Force | Out-Null
    Copy-Item -LiteralPath "$base\$LibFrom\game.so", "$base\$LibFrom\generation.txt" -Destination $lib
    if ($Cps -and (Test-Path -LiteralPath "$base\play\cps")) { Copy-Item -LiteralPath "$base\play\cps" -Destination "$d\cps" -Recurse }
    $dirs[$n] = $d
}

function Start-Launcher([string]$dir, [hashtable]$vars) {
    foreach ($k in $vars.Keys) { Set-Item -Path "env:$k" -Value $vars[$k] }
    try { Start-Process -FilePath "$dir\neogeo-launcher.exe" -WorkingDirectory $dir -PassThru }
    finally { foreach ($k in $vars.Keys) { Remove-Item -Path "env:$k" -ErrorAction SilentlyContinue } }
}

if ($Service) {
    # ---- the match service way (a short code, as a cps2recomp game): cps2recomp's own test copy of the service, on this
    # PC only (needs Node). The host's game shows the code; it is put on the clipboard for the joining launcher. ----
    $url = 'http://127.0.0.1:8787'
    $env:PORT = '8787'
    $svc = Start-Process -FilePath 'node' -ArgumentList 'dev-service.mjs' -WorkingDirectory "$base\cps2recomp\online" -PassThru -WindowStyle Hidden
    Remove-Item env:PORT
    Start-Sleep -Seconds 2
    $h = Start-Launcher $dirs['a'] @{
        NGL_GUI_SIZE = '960x600'; ARCADERECOMP_ONLINE_SERVICE = $url; NGL_NET_TEST_ANSWERS = 'y'; NGL_NET_TEST_ANSWER_MS = '2500'; ARCADERECOMP_NET_FORWARD = 'off'; NGL_GUI_TEST_ONLINE_HOST_NOW = $Game
        NGL_GUI_TEST_GAME_ARGS = $GameArgs; NGL_GUI_TEST_GAME_LOG = "$($dirs['a'])\game.log"; NGL_PRESENT_SHOT = "$($dirs['a'])\wait.bmp@300"
    }
    $code = ''
    foreach ($i in 1..50) {
        Start-Sleep -Milliseconds 500
        if (Test-Path -LiteralPath "$($dirs['a'])\game.log") {
            $m = Select-String -LiteralPath "$($dirs['a'])\game.log" -Pattern "match's code is ([A-Z0-9]{3}-[A-Z0-9]{3})" | Select-Object -First 1
            if ($m) { $code = $m.Matches[0].Groups[1].Value; break }
        }
    }
    "the host's game was given the code: '$code'"
    Start-Sleep -Seconds 6     # (the picture of the waiting game is taken meanwhile)
    Set-Clipboard -Value "the code is $code"
    # the friend: Join a match, the code pasted (2.5 s), JOIN (4 s)
    $j = Start-Launcher $dirs['b'] @{
        NGL_GUI_SIZE = '960x600'; ARCADERECOMP_ONLINE_SERVICE = $url; ARCADERECOMP_NET_FORWARD = 'off'; NGL_GUI_TEST_ONLINE_JOIN = '1'
        NGL_GUI_KEYS_LATER = '2500:e;4000:be'
        NGL_GUI_TEST_GAME_ARGS = ($GameArgs -replace '11', '12'); NGL_GUI_TEST_GAME_LOG = "$($dirs['b'])\game.log"
    }
    Start-Sleep -Seconds $Seconds
    $mine = @($h.Id, $j.Id)
    $games = Get-CimInstance Win32_Process | Where-Object { $mine -contains $_.ParentProcessId }
    foreach ($g in $games) { Stop-Process -Id $g.ProcessId -Force -ErrorAction SilentlyContinue }
    Start-Sleep -Milliseconds 800
    foreach ($id in $mine + $svc.Id) { Stop-Process -Id $id -Force -ErrorAction SilentlyContinue }
    # a picture of the Join page with the code in it (taking it ends that launcher)
    $p = Start-Launcher $dirs['b'] @{ NGL_GUI_SIZE = '960x600'; ARCADERECOMP_ONLINE_SERVICE = $url; NGL_GUI_TEST_ONLINE_JOIN = '1'
        NGL_GUI_KEYS_LATER = '1200:e'; NGL_GUI_SHOT = "$($dirs['b'])\join.bmp@2500" }
    $p.WaitForExit(15000) | Out-Null
    if (!$p.HasExited) { Stop-Process -Id $p.Id -Force }
    if ($null -ne $clipBefore) { Set-Clipboard -Value $clipBefore }
    "games started by the two launchers: $(@($games).Count)"
    Add-Type -AssemblyName System.Drawing
    foreach ($f in "$($dirs['a'])\wait", "$($dirs['b'])\join") {
        if (Test-Path -LiteralPath "$f.bmp") { $i = [System.Drawing.Image]::FromFile("$f.bmp"); $i.Save("$f.png", [System.Drawing.Imaging.ImageFormat]::Png); $i.Dispose(); "picture: $f.png" }
    }
    foreach ($n in 'a', 'b') {
        "---- side $n ----"
        if (Test-Path -LiteralPath "$($dirs[$n])\game.log") {
            Get-Content -LiteralPath "$($dirs[$n])\game.log" | Where-Object { $_ -match 'online' } |
                ForEach-Object { $_ -replace '\d+\.\d+\.(\d+\.\d+:\d+)', 'x.x.$1' } | Select-Object -First 16
        } else { 'no game output' }
        Get-Content -LiteralPath "$($dirs[$n])\user\cache\neogeo-launcher\launcher.log" -Tail 2 -ErrorAction SilentlyContinue
    }
    return
}

# (a picture of a launcher's window ends that launcher: NGL_GUI_SHOT is not used here)
# the host: opens Host a match for the game, makes its code (1.5 s), pastes the reply code (12 s), starts (14.5 s)
$h = Start-Launcher $dirs['a'] @{
    NGL_GUI_SIZE = '960x600'; NGL_GUI_TEST_ONLINE_HOST = $Game; NGL_GUI_KEYS_LATER = '1500:e;12000:be;14500:be'
    NGL_GUI_TEST_GAME_ARGS = $GameArgs; NGL_GUI_TEST_GAME_LOG = "$($dirs['a'])\game.log"
}
Start-Sleep -Seconds 5
$hostCode = try { Get-Clipboard -Raw } catch { '' }
# the friend: opens Join a match, pastes the host's code (1.5 s; its reply code is then on the clipboard), starts (12 s)
$j = Start-Launcher $dirs['b'] @{
    NGL_GUI_SIZE = '960x600'; NGL_GUI_TEST_ONLINE_JOIN = '1'; NGL_GUI_KEYS_LATER = '1500:e;12000:bbe'
    NGL_GUI_TEST_GAME_ARGS = ($GameArgs -replace '11', '12'); NGL_GUI_TEST_GAME_LOG = "$($dirs['b'])\game.log"
}
Start-Sleep -Seconds 5
$replyCode = try { Get-Clipboard -Raw } catch { '' }
Start-Sleep -Seconds ($Seconds - 10)

# only what this test started: the two launchers and the games they started
$mine = @($h.Id, $j.Id)
$games = Get-CimInstance Win32_Process | Where-Object { $mine -contains $_.ParentProcessId }
foreach ($g in $games) { Stop-Process -Id $g.ProcessId -Force -ErrorAction SilentlyContinue }
Start-Sleep -Milliseconds 800
foreach ($id in $mine) { Stop-Process -Id $id -Force -ErrorAction SilentlyContinue }
if ($null -ne $clipBefore) { Set-Clipboard -Value $clipBefore }

function Mask([string]$c) { if ($c -and $c.Length -gt 12) { $c.Substring(0, 9) + '...(' + $c.Length + ' characters)' } else { "'$c'" } }
"host code on the clipboard:  $(Mask $hostCode)"
"reply code on the clipboard: $(Mask $replyCode)"
"games started by the two launchers: $(@($games).Count)"
Add-Type -AssemblyName System.Drawing
foreach ($n in 'a', 'b') {
    $bmp = "$($dirs[$n])\shot.bmp"
    if (Test-Path -LiteralPath $bmp) { $i = [System.Drawing.Image]::FromFile($bmp); $i.Save("$($dirs[$n])\shot.png", [System.Drawing.Imaging.ImageFormat]::Png); $i.Dispose() }
    "---- side $n ----"
    if (Test-Path -LiteralPath "$($dirs[$n])\game.log") {
        Get-Content -LiteralPath "$($dirs[$n])\game.log" | Where-Object { $_ -match 'online|match|netplay|Waiting|joined|player' } |
            ForEach-Object { $_ -replace '\d+\.\d+\.(\d+\.\d+:\d+)', 'x.x.$1' } | Select-Object -First 14
    } else { 'no game output' }
    Get-Content -LiteralPath "$($dirs[$n])\user\cache\neogeo-launcher\launcher.log" -Tail 3 -ErrorAction SilentlyContinue
}



