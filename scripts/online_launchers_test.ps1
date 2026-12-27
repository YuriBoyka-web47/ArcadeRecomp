# Online play as players do it, on this PC, hidden: launchers that each have the game's ZIP in "games" and nothing else.
# One hosts and gets a code, the others paste the code and press Join; then all play. The match service is cps2recomp's own
# test copy of it, on this PC only (needs Node). No router is asked; the game asks a STUN server for its address, as always.
#   online_launchers_test.ps1 -Package <unpacked package> -Zip <game ZIP> -Set <game id> [-Players 2..4] [-Out <empty folder>]
#   -Neo: a Neo Geo game (Set is then only its name here). Its launchers get it ready first; -Ready <user\cache folder>: made earlier
#   -Service <online_service.txt>: through the real match service whose address is in that file, instead of the test copy
param([Parameter(Mandatory)][string]$Package, [Parameter(Mandatory)][string]$Zip, [Parameter(Mandatory)][string]$Set, [ValidateRange(2, 4)][int]$Players = 2,
      [string]$Out = "$env:TEMP\ag-online", [int]$ServicePort = 8795, [int]$Seconds = 20, [switch]$Neo, [string]$Ready = '', [string]$Service = '')
$ErrorActionPreference = 'Stop'; Add-Type -AssemblyName System.Drawing
$src = Get-Content -LiteralPath "$PSScriptRoot\pilot_play_test.ps1" -Raw
foreach ($m in "Add-Type -ReferencedAssemblies|`n'@|3", "function EnvBlock|`n}|2") { $x = $m.Split('|'); $a = $src.IndexOf($x[0]); $b = $src.IndexOf($x[1], $a); Invoke-Expression ($src.Substring($a, $b - $a + [int]$x[2])) }
$script:bad = 0; $script:n = 0
function Check([bool]$ok, [string]$what, [string]$more = '') { $script:n++; if (!$ok) { $script:bad++ }; "$(if ($ok) { 'pass' } else { 'FAIL' })  ${Set}, ${Players}: $what$(if ($more) { " | $more" })" }
function Lines([string]$f) { if (Test-Path -LiteralPath $f) { $s = [IO.FileStream]::new($f, 'Open', 'Read', 'ReadWrite,Delete'); $t = [IO.StreamReader]::new($s); $r = $t.ReadToEnd() -split "`r?`n"; $t.Dispose(); $r } else { @() } }
$env:PORT = "$ServicePort"; $svc = Start-Process node -ArgumentList 'dev-service.mjs' -WorkingDirectory "$PSScriptRoot\..\cps2recomp\online" -PassThru -WindowStyle Hidden; Remove-Item env:PORT
$url = "http://127.0.0.1:$ServicePort"; if ($Service) { $url = (Select-String -LiteralPath $Service -Pattern '^\s*(https?://\S+)' | Select-Object -First 1).Matches[0].Groups[1].Value }; $runs = @(); $clock = [Diagnostics.Stopwatch]::StartNew()
function Pump([int]$ms) { $c = [Diagnostics.Stopwatch]::StartNew(); do { foreach ($r in $runs) { $r.Look() }; Start-Sleep -Milliseconds 20 } while ($c.ElapsedMilliseconds -lt $ms) }
function Until([int]$s, [scriptblock]$is) { $c = [Diagnostics.Stopwatch]::StartNew(); while ($c.Elapsed.TotalSeconds -lt $s) { if (& $is) { return $true }; Pump 200 }; return $false }
function Game($r) { foreach ($p in $r.Pids()) { if ($p -ne $r.Pid -and $r.Exit($p) -lt 0) { return $p } }; return 0 }
try {
    for ($i = 1; $i -le $Players; $i++) {
        $d = "$Out\p$i"; New-Item -ItemType Directory -Force $d | Out-Null
        if (!(Test-Path "$d\arcade-launcher.exe")) { Copy-Item "$Package\*" $d -Recurse -Exclude user, games }
        Copy-Item "$Package\arcade-launcher.exe", "$Package\runtime" $d -Recurse -Force
        if (Test-Path "$d\user") { Remove-Item "$d\user" -Recurse -Force }   # (made by this test)
        if (Test-Path "$d\games") { Get-ChildItem "$d\games" -Filter *.zip | Remove-Item -Force }   # (copies this test made earlier)
        New-Item -ItemType Directory -Force "$d\games", "$d\user\config\neogeo-launcher" | Out-Null; Copy-Item -LiteralPath $Zip "$d\games"
        [IO.File]::WriteAllText("$d\user\config\neogeo-launcher\launcher.ini", "auto_check_updates=0`nnet_players=$Players`nnet_name=Tester$i`nnet_door=0`n")
    }
    $name = [IO.Path]::GetFileName($Zip); $log = 1..$Players | ForEach-Object { "$Out\p$_\user\config\neogeo-launcher\cps\$Set\game.log" }
    if ($Neo) { $log = 1..$Players | ForEach-Object { "$Out\p$_\user\cache\neogeo-launcher\online_log.txt" }; if ($Ready) { 1..$Players | ForEach-Object { New-Item -ItemType Directory -Force "$Out\p$_\user\cache\neogeo-launcher" | Out-Null; Copy-Item "$Ready\neogeo-launcher\recomp" "$Out\p$_\user\cache\neogeo-launcher" -Recurse } } }
    $common = @{ SDL_AUDIODRIVER = 'dummy'; ARCADERECOMP_ONLINE_SERVICE = $url; ARCADERECOMP_NET_FORWARD = 'off'; NGL_TEST_CLIPBOARD = "$Out\clip.txt"; ARCADERECOMP_NET_TEST_ANSWERS = 'y,y,y'; ARCADERECOMP_NET_TEST_ANSWER_MS = '800'; NGL_NET_TEST_ANSWERS = 'y'; NGL_NET_TEST_ANSWER_MS = '800' }
    # the host's launcher looks at the ZIP first, as a new player's does; then it hosts
    $first = [HiddenRun]::new("$Out\p1\arcade-launcher.exe", '', "$Out\p1", (EnvBlock ($common + @{ NGL_GUI_TEST_LIST = "$Out\list.txt" }))); $runs = @($first)
    $w = $first.WaitWindow($first.Pid, 15000); [void](Until 15 { (Lines "$Out\list.txt") -match "`t" }); Pump 2500; $first.Close($w); [void]$first.WaitExit($first.Pid, 8000); $first.Dispose(); $runs = @()
    $h = [HiddenRun]::new("$Out\p1\arcade-launcher.exe", '', "$Out\p1", (EnvBlock ($common + @{ NGL_GUI_TEST_ONLINE_HOST_NOW = $name }))); $runs = @($h)
    $code = ''; [void](Until 45 { $m = Lines $log[0] | Select-String "match's code is ([A-Z0-9]{3}-[A-Z0-9]{3})" | Select-Object -First 1; if ($m) { $script:code = $m.Matches[0].Groups[1].Value }; [bool]$m })
    Check ($code -ne '') 'the added game hosts and shows a code' $code
    if ($code) {
        Set-Content -LiteralPath "$Out\clip.txt" "the code is $code"
        for ($i = 2; $i -le $Players; $i++) {
            if ($i -gt 2) { Check (-not ((Lines $log[0]) -match 'the match is on')) "the match waits for player $i" }
            $runs += [HiddenRun]::new("$Out\p$i\arcade-launcher.exe", '', "$Out\p$i", (EnvBlock ($common + @{ NGL_GUI_TEST_ONLINE_JOIN = '1'; NGL_GUI_KEYS_LATER = '5000:e;6500:e' })))
            [void](Until 25 { (Lines $log[0]) -match "Tester$i" })
        }
        $on = Until 25 { @($log | Where-Object { (Lines $_) -match 'the match is on' }).Count -eq $Players }
        Check $on "the match is on at every launcher" "$(@($log | Where-Object { (Lines $_) -match 'the match is on' }).Count) of $Players"
        if ($on) {
            $games = $runs | ForEach-Object { Game $_ }
            $c = [Diagnostics.Stopwatch]::StartNew(); $k = 0
            while ($c.Elapsed.TotalSeconds -lt $Seconds) { for ($i = 0; $i -lt $Players; $i++) { $x = $runs[$i].Window($games[$i]); $runs[$i].Key($x, @(0x35, 0x31, 0x41, 0x27)[($k + $i) % 4], 60) }; $k++; Pump 150 }
            for ($i = 0; $i -lt $Players; $i++) { $runs[$i].Key($runs[$i].Window($games[$i]), 0x7B, 60) }; Pump 1500   # (F12: the game's own picture)
            for ($i = 0; $i -lt $Players; $i++) { Get-ChildItem "$(Split-Path $log[$i])\screenshots\*.png" -ErrorAction SilentlyContinue | Sort-Object LastWriteTime | Select-Object -Last 1 | Copy-Item -Destination "$Out\${Set}_p$($i + 1)of$Players.png" }
            Check (@($games | Where-Object { $_ }).Count -eq $Players -and @(0..($Players - 1) | Where-Object { $runs[$_].Exit($games[$_]) -ge 0 }).Count -eq 0) "all still playing after $Seconds s"
            Check (@($log | Where-Object { (Lines $_) -match 'desync|came apart|not the same' }).Count -eq 0) 'no launcher reports a different game'
            $last = $Players - 1; $runs[$last].Close($runs[$last].Window($games[$last])); $gone = $runs[$last].WaitExit($games[$last], 9000)
            Check ($gone -eq 0) 'a player leaves: that game ends well' "exit $gone"
            Pump 3000; Check ($runs[0].Exit($games[0]) -lt 0 -or $runs[0].Exit($games[0]) -eq 0) 'the host does not crash when one leaves'
        }
    }
    if ($script:bad) { for ($i = 0; $i -lt $Players; $i++) { "--- player $($i + 1)"; Lines $log[$i] | Where-Object { $_ -match 'online|Arcade Games' } | Select-Object -Last 6; Lines "$Out\p$($i + 1)\user\cache\neogeo-launcher\launcher.log" | Select-Object -Last 3 } }
} finally { foreach ($r in $runs) { $r.Dispose() }; Stop-Process -Id $svc.Id -Force -ErrorAction SilentlyContinue }
"$($script:n - $script:bad) of $($script:n) passed ($Set, $Players players, $([int]$clock.Elapsed.TotalSeconds) s)"; if ($script:bad) { exit 1 }
