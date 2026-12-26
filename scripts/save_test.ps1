# Saving in one game, hidden: F5, F9, F8, F7, many in a row, Continue, damaged files, a program ended while it saves.
# -App <launcher folder> -Zip <game> -Out <folder for pictures>, and -Set <CPS game id> or -Neo <id of a prepared Neo Geo game>.
# It deletes the states of that game in that launcher folder: use a copy made for tests.
param([Parameter(Mandatory)][string]$App, [Parameter(Mandatory)][string]$Zip, [string]$Set, [string]$Neo, [string]$Out = $env:TEMP)
if (-not $Set -and -not $Neo) { throw 'Give -Set or -Neo.' }
[void](New-Item -ItemType Directory -Force $Out)
$src = Get-Content "$PSScriptRoot\pilot_play_test.ps1" -Raw; Add-Type -AssemblyName System.Drawing
foreach ($m in "Add-Type -ReferencedAssemblies|`n'@|3", "function EnvBlock|`n}|2") { $x = $m.Split('|'); $a = $src.IndexOf($x[0]); $b = $src.IndexOf($x[1], $a); Invoke-Expression ($src.Substring($a, $b - $a + [int]$x[2])) }
$name = if ($Set) { $Set } else { 'neo' }; $bad = 0; $ok = 0
function Say([string]$what, [bool]$good, [string]$more) { if ($good) { $script:ok++ } else { $script:bad++ }; "$(if ($good) { 'pass' } else { 'FAIL' })  ${name}: $what | $more" }
if ($Set) { $keep = "$App\user\config\neogeo-launcher\cps\$Set"; $auto = "$keep\auto.bin"; $slot = "$keep\state1.bin"; $line = " --ag-cps play $Set `"$Zip`"" }
else { $keep = "$App\user\data\neogeo-launcher\states\$Neo"; $auto = "$keep\slot0.state"; $slot = "$keep\slot1.state"; $line = " `"$Zip`" --no-auto-recomp" }
if (Test-Path $keep) { Get-ChildItem $keep -Include 'state*.bin','auto.bin','*.state','*.new','*.tmp' -Recurse | Remove-Item }
function Start-It([string]$more) { $script:r = [HiddenRun]::new("$App\arcade-launcher.exe", $line + $more, $App, (EnvBlock @{ SDL_AUDIODRIVER = 'dummy'; NGL_PRESENT_SHOT = "$Out\${name}_shot.bmp@30" })); $script:w = $r.WaitWindow($r.Pid, 20000); $r.Wait(2500); $script:w = $r.WaitWindow($r.Pid, 9000) }
function Leftovers { @(Get-ChildItem $keep -Include '*.new','*.tmp' -Recurse).Count }
Start-It ''; $r.Wait(13000)
$r.Key($w, 0x74, 60); $r.Wait(700); Say 'F5 saves' (Test-Path $slot) "$((Get-Item $slot -EA SilentlyContinue).Length) bytes"
$t0 = (Get-Item $slot).LastWriteTimeUtc; $r.Wait(1500)
for ($i = 0; $i -lt 30; $i++) { $r.Key($w, 0x74, 30); $r.Key($w, 0x78, 30); if ($i % 3 -eq 0) { $r.Key($w, 0x77, 30) } }
$r.Wait(500); Say '30 times F5, F9 and F8 quickly' ($r.Exit($r.Pid) -lt 0 -and $r.Answers($w, 3000) -ge 0 -and (Get-Item $slot).LastWriteTimeUtc -gt $t0) "still running, no part files: $(Leftovers)"
$r.Key($w, 0x76, 60); $r.Wait(200); $r.Key($w, 0x74, 60); $r.Wait(700); $two = $slot -replace '1\.(bin|state)$', '2.$1'; Say 'F7 then F5: slot 2' (Test-Path $two) (Split-Path $two -Leaf)
$r.Close($w); $c = $r.WaitExit($r.Pid, 15000); Say 'closed: progress kept' ($c -eq 0 -and (Test-Path $auto)) "exit $c, $((Get-Item $auto -EA SilentlyContinue).Length) bytes"; $r.Dispose()
# damaged files: a byte changed, and half a file; the game goes on
$bytes = [IO.File]::ReadAllBytes($slot); $x = $bytes.Clone(); $x[[int]($x.Length / 2)] = $x[[int]($x.Length / 2)] -bxor 0x55; [IO.File]::WriteAllBytes($slot, $x); [IO.File]::WriteAllBytes($two, $bytes[0..([int]($bytes.Length / 2))])
$kept = (Get-FileHash $auto).Hash; Start-It ' --continue'; $r.Wait(4000); Say 'Continue starts' ($r.Exit($r.Pid) -lt 0) "window '$($r.Title($w))'"
$r.Key($w, 0x78, 60); $r.Wait(700); $r.Key($w, 0x76, 60); $r.Wait(200); $r.Key($w, 0x78, 60); $r.Wait(700); Say 'damaged saves are refused, the game goes on' ($r.Exit($r.Pid) -lt 0 -and $r.Answers($w, 3000) -ge 0) 'one byte changed; half a file'
# ended from outside while it saves: what is there afterwards is whole
$r.Key($w, 0x75, 60); for ($i = 0; $i -lt 8; $i++) { $r.Key($w, 0x74, 5) }; $r.Dispose(); $len = (Get-Item $slot).Length
Say 'ended in the middle of saving: progress file untouched' ((Get-FileHash $auto).Hash -eq $kept) "slot 1 has $len bytes"
Start-It ''; $r.Wait(3000); $r.Key($w, 0x78, 60); $r.Wait(800); Say 'and slot 1 loads' ($r.Exit($r.Pid) -lt 0 -and $r.Answers($w, 3000) -ge 0) 'started again, F9'; $r.Dispose()
"$ok of $($ok + $bad) passed ($name)"; exit $bad
