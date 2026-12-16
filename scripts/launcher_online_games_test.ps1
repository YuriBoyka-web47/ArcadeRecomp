# Online play through two launchers (launcher_online_test.ps1), for several games one after the other, with the result
# of each in one line: the match came on at both sides, and both had the same game on every frame.
#   powershell -ExecutionPolicy Bypass -File scripts\launcher_online_games_test.ps1 -Games punisheru.zip,sfa3u.zip
param([string]$Games, [int]$Seconds = 35)
$base = Split-Path -Parent $PSScriptRoot
foreach ($g in $Games -split ',') {
    & powershell -ExecutionPolicy Bypass -File "$base\scripts\launcher_online_test.ps1" -Game $g -Seconds $Seconds -Cps -GameArgs '--auto 11:0:1 --hash-log h.txt' | Out-Null
    $on = 0; $h = @()
    foreach ($s in 'a', 'b') {
        $d = "$base\work\gui_$s"
        if ((Test-Path "$d\game.log") -and (Select-String -Path "$d\game.log" -Pattern 'the match is on' -Quiet)) { $on++ }
        $h += , @(if (Test-Path "$d\h.txt") { Get-Content "$d\h.txt" })
    }
    $n = [Math]::Min($h[0].Count, $h[1].Count) - 1; $bad = 0       # (the last line may be cut off: the games are stopped)
    for ($i = 0; $i -lt $n; $i++) { if ($h[0][$i] -ne $h[1][$i]) { $bad++ } }
    "$(if ($on -eq 2 -and $n -gt 300 -and -not $bad) { 'PASSED' } else { 'FAILED' }) ${g}: match on at $on of 2 sides, $n frames, $bad different"
}
