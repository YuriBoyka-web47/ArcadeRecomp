# SPDX-License-Identifier: GPL-3.0-only
# Tasks 04A.1-B, C and F: repeat play, bad inputs and automatic preparation of each game, and the two together, on the staged Windows test package (stage_pilot.sh) or a pilot folder.
# Needs only Windows PowerShell 5.1: no MSYS2, Git, compiler or Python. Uses your own ZIPs, which it only reads.
#   powershell -ExecutionPolicy Bypass -File scripts\pilot_play_test.ps1 -Package <folder with arcade-launcher.exe> -Zip <dino.zip> -Also <ffight.zip> -Out <new folder>
# One game alone: leave -Also out. A ZIP is named after its game's id here (sfa3.zip); the launcher itself takes any name.
# Each case runs in its own copy of the package, on a desktop nobody sees: real windows, real key messages, no sound from
# the speakers (the game's sound goes to a file, which is measured). Every program started is listed.
# Never commit the output folder: it holds copies of your ZIP, settings and pictures of the game.
param(
    [Parameter(Mandatory = $true)][string]$Package,
    [Parameter(Mandatory = $true)][string]$Zip,
    [string]$Also,
    [Parameter(Mandatory = $true)][string]$Out,
    [ValidateSet('all', 'play', 'inputs', 'prepare', 'together')][string]$Only = 'all',
    [int]$PlaySeconds = 15
)
$ErrorActionPreference = 'Stop'
$Package = (Resolve-Path -LiteralPath $Package).Path; $Zips = @($Zip, $Also) | Where-Object { $_ } | ForEach-Object { (Resolve-Path -LiteralPath $_).Path }
# The games: what the library calls them, their module (scripts/pilot_titles.txt), and how long until the title takes Start
# (Final Fight shows its region warning first, about 16 seconds)
$Games = @{
    sfa = @{ Name = 'Street Fighter Alpha'; Module = 'ag-sfa-v1.dll'; Boot = 20000 }; sfa3 = @{ Name = 'Street Fighter Alpha 3'; Module = 'ag-sfa3-v1.dll'; Boot = 25000 }; punisher = @{ Name = 'The Punisher'; Module = 'ag-punisher-v1.dll'; Boot = 12000 }
    dino = @{ Name = 'Cadillacs'; Module = 'ag-dino-v1.dll'; Boot = 6000 }; ffight = @{ Name = 'Final Fight'; Module = 'ag-ffight-v1.dll'; Boot = 16000 } }
foreach ($z in $Zips) { if (-not $Games.ContainsKey([IO.Path]::GetFileNameWithoutExtension($z).ToLower())) { throw "Not named after a game this package plays: $z" } }
if ($Only -eq 'together' -and @($Zips).Count -ne 2) { throw 'Name both ZIPs: -Zip and -Also' }
if ($Only -eq 'together' -and @($Zips | Where-Object { [IO.Path]::GetFileName($_) -notin 'dino.zip', 'ffight.zip' })) { throw '-Only together is for dino.zip and ffight.zip' }
if (-not (Test-Path -LiteralPath "$Package\arcade-launcher.exe")) { throw "No arcade-launcher.exe in $Package" }
if (Test-Path -LiteralPath $Out) { throw "The output folder exists already: $Out" }
$Out = (New-Item -ItemType Directory -Path $Out).FullName
Add-Type -AssemblyName System.IO.Compression, System.IO.Compression.FileSystem, System.Drawing

Add-Type -ReferencedAssemblies System.Drawing -TypeDefinition @'
using System; using System.Collections.Generic; using System.Drawing; using System.Runtime.InteropServices; using System.Text; using System.Threading;
// One program on a hidden desktop of its own, in a job: everything it starts is noted, and only that is ever ended.
public class HiddenRun : IDisposable {
    [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Unicode)] struct SI { public int cb; public string r, desk, title; public int x, y, w, h, cx, cy, fill, flags; public short show, r2; public IntPtr r3, i, o, e; }
    [StructLayout(LayoutKind.Sequential)] struct PI { public IntPtr p, t; public int pid, tid; }
    [StructLayout(LayoutKind.Sequential)] struct PORT { public IntPtr key, port; }
    [StructLayout(LayoutKind.Sequential)] public struct RECT { public int l, t, r, b; }
    [DllImport("user32", CharSet = CharSet.Unicode, SetLastError = true)] static extern IntPtr CreateDesktopW(string n, IntPtr a, IntPtr b, int f, uint access, IntPtr s);
    [DllImport("user32")] static extern bool CloseDesktop(IntPtr d);
    [DllImport("kernel32", CharSet = CharSet.Unicode, SetLastError = true)] public static extern bool CreateHardLink(string made, string from, IntPtr none);
    delegate bool Each(IntPtr w, IntPtr l);
    [DllImport("user32")] static extern bool EnumDesktopWindows(IntPtr d, Each e, IntPtr l);
    [DllImport("user32")] static extern int GetWindowThreadProcessId(IntPtr w, out int pid);
    [DllImport("user32", CharSet = CharSet.Unicode)] static extern int GetWindowTextW(IntPtr w, StringBuilder s, int n);
    [DllImport("user32")] static extern bool IsWindowVisible(IntPtr w);
    [DllImport("user32")] static extern bool GetClientRect(IntPtr w, out RECT r);
    [DllImport("user32")] static extern bool PostMessageW(IntPtr w, uint m, IntPtr a, IntPtr b);
    [DllImport("user32")] static extern uint MapVirtualKeyW(uint c, uint t);
    [DllImport("user32")] static extern bool SetThreadDesktop(IntPtr d);
    [DllImport("user32")] static extern bool PrintWindow(IntPtr w, IntPtr dc, uint f);
    [DllImport("kernel32", CharSet = CharSet.Unicode, SetLastError = true)] static extern bool CreateProcessW(string a, StringBuilder c, IntPtr p, IntPtr t, bool inh, uint f, IntPtr env, string dir, ref SI s, out PI i);
    [DllImport("kernel32")] static extern IntPtr CreateJobObjectW(IntPtr a, IntPtr n);
    [DllImport("kernel32")] static extern bool AssignProcessToJobObject(IntPtr j, IntPtr p);
    [DllImport("kernel32")] static extern bool SetInformationJobObject(IntPtr j, int c, ref PORT i, int n);
    [DllImport("kernel32")] static extern bool TerminateJobObject(IntPtr j, uint c);
    [DllImport("kernel32")] static extern IntPtr CreateIoCompletionPort(IntPtr f, IntPtr p, IntPtr k, uint n);
    [DllImport("kernel32")] static extern bool GetQueuedCompletionStatus(IntPtr p, out uint n, out IntPtr k, out IntPtr o, uint ms);
    [DllImport("kernel32")] static extern uint ResumeThread(IntPtr t);
    [DllImport("kernel32")] static extern IntPtr OpenProcess(uint a, bool i, int pid);
    [DllImport("kernel32", CharSet = CharSet.Unicode)] static extern bool QueryFullProcessImageNameW(IntPtr p, uint f, StringBuilder s, ref int n);
    [DllImport("kernel32")] static extern uint WaitForSingleObject(IntPtr h, uint ms);
    [DllImport("kernel32")] static extern bool GetExitCodeProcess(IntPtr h, out uint c);
    [DllImport("kernel32")] static extern bool CloseHandle(IntPtr h);
    IntPtr desk, job, port, proc; public int Pid; static int count;
    Dictionary<int, IntPtr> handles = new Dictionary<int, IntPtr>(); Dictionary<int, string> names = new Dictionary<int, string>(); List<int> order = new List<int>();
    public HiddenRun(string exe, string args, string dir, string env) {
        string name = "ArcadePilotTest" + System.Diagnostics.Process.GetCurrentProcess().Id + "_" + Interlocked.Increment(ref count);
        desk = CreateDesktopW(name, IntPtr.Zero, IntPtr.Zero, 0, 0x10000000, IntPtr.Zero); if (desk == IntPtr.Zero) throw new Exception("no desktop");
        job = CreateJobObjectW(IntPtr.Zero, IntPtr.Zero); port = CreateIoCompletionPort(new IntPtr(-1), IntPtr.Zero, IntPtr.Zero, 1);
        PORT a; a.key = IntPtr.Zero; a.port = port; SetInformationJobObject(job, 7, ref a, Marshal.SizeOf(a));
        SI s = new SI(); s.cb = Marshal.SizeOf(s); s.desk = name; PI p; IntPtr block = Marshal.StringToHGlobalUni(env);
        bool ok = CreateProcessW(exe, new StringBuilder("\"" + exe + "\"" + args), IntPtr.Zero, IntPtr.Zero, false, 0x4 | 0x400, block, dir, ref s, out p);
        int err = Marshal.GetLastWin32Error(); Marshal.FreeHGlobal(block); if (!ok) throw new Exception("cannot start, error " + err);
        AssignProcessToJobObject(job, p.p); proc = p.p; Pid = p.pid; ResumeThread(p.t); CloseHandle(p.t); Look();
    }
    // Programs the job reported since the last look
    public void Look() {
        uint what; IntPtr k, o;
        while (GetQueuedCompletionStatus(port, out what, out k, out o, 0)) {
            if (what != 6) continue; int pid = o.ToInt32(); if (names.ContainsKey(pid)) continue;
            IntPtr h = OpenProcess(0x101000, false, pid); StringBuilder s = new StringBuilder(1024); int n = 1024;
            names[pid] = h != IntPtr.Zero && QueryFullProcessImageNameW(h, 0, s, ref n) ? s.ToString() : "(ended before it could be named)";
            if (h != IntPtr.Zero) handles[pid] = h; order.Add(pid);
        }
    }
    public void Wait(int ms) { System.Diagnostics.Stopwatch c = System.Diagnostics.Stopwatch.StartNew(); do { Look(); Thread.Sleep(10); } while (c.ElapsedMilliseconds < ms); Look(); }
    public string[] Programs() { Look(); List<string> l = new List<string>(); foreach (int p in order) l.Add(names[p]); return l.ToArray(); }
    public int[] Pids() { Look(); return order.ToArray(); }
    // The exit code, or -1 while it runs
    public long Exit(int pid) { IntPtr h = pid == Pid ? proc : handles.ContainsKey(pid) ? handles[pid] : IntPtr.Zero; uint c; if (h == IntPtr.Zero || WaitForSingleObject(h, 0) != 0) return -1; GetExitCodeProcess(h, out c); return c; }
    public long WaitExit(int pid, int ms) { System.Diagnostics.Stopwatch c = System.Diagnostics.Stopwatch.StartNew(); while (c.ElapsedMilliseconds < ms && Exit(pid) < 0) { Look(); Thread.Sleep(10); } return Exit(pid); }
    public IntPtr Window(int pid) {
        IntPtr found = IntPtr.Zero; long best = 0;
        EnumDesktopWindows(desk, delegate(IntPtr w, IntPtr l) { int p; GetWindowThreadProcessId(w, out p); RECT r;
            if (p == pid && GetClientRect(w, out r)) { StringBuilder s = new StringBuilder(200); GetWindowTextW(w, s, 200); long z = (long)r.r * r.b; if (s.Length > 0 && z > best) { best = z; found = w; } } return true; }, IntPtr.Zero);
        return found;
    }
    public string Title(IntPtr w) { StringBuilder s = new StringBuilder(200); GetWindowTextW(w, s, 200); return s.ToString(); }
    public IntPtr WaitWindow(int pid, int ms) { System.Diagnostics.Stopwatch c = System.Diagnostics.Stopwatch.StartNew(); IntPtr w = IntPtr.Zero; while (c.ElapsedMilliseconds < ms && w == IntPtr.Zero && Exit(pid) < 0) { w = Window(pid); if (w == IntPtr.Zero) Wait(50); } return w; }
    // A key as Windows sends it to the window: down, held, up
    public void Key(IntPtr w, int vk, int held) {
        uint scan = MapVirtualKeyW((uint)vk, 0); bool ext = vk >= 0x21 && vk <= 0x28; long l = 1 | ((long)scan << 16) | (ext ? 1L << 24 : 0);
        PostMessageW(w, 0x100, new IntPtr(vk), new IntPtr(l)); Wait(held); PostMessageW(w, 0x101, new IntPtr(vk), new IntPtr(l | 0xC0000000L));
    }
    // (move and press together: the launcher asks Windows for the real pointer between two frames, and that one is never moved)
    public void Click(IntPtr w, int x, int y) { IntPtr at = new IntPtr((y << 16) | x); PostMessageW(w, 0x200, IntPtr.Zero, at); PostMessageW(w, 0x201, new IntPtr(1), at); Wait(150); PostMessageW(w, 0x200, new IntPtr(1), at); PostMessageW(w, 0x202, IntPtr.Zero, at); Wait(500); }
    [DllImport("user32")] static extern IntPtr SendMessageTimeoutW(IntPtr w, uint m, IntPtr a, IntPtr b, uint f, uint ms, out IntPtr r);
    // How long the window takes to answer; -1: not within the time
    public long Answers(IntPtr w, int ms) { System.Diagnostics.Stopwatch c = System.Diagnostics.Stopwatch.StartNew(); IntPtr r; return SendMessageTimeoutW(w, 0, IntPtr.Zero, IntPtr.Zero, 0, (uint)ms, out r) == IntPtr.Zero ? -1 : c.ElapsedMilliseconds; }
    public void Close(IntPtr w) { PostMessageW(w, 0x10, IntPtr.Zero, IntPtr.Zero); }
    // The window's picture, on a thread that belongs to the hidden desktop; how many different colours it has says if it is blank
    public int Picture(IntPtr w, string file) {
        int colours = 0; Exception bad = null;
        Thread t = new Thread(delegate() { try { SetThreadDesktop(desk); RECT r; GetClientRect(w, out r); if (r.r < 1 || r.b < 1) return;
            using (Bitmap b = new Bitmap(r.r, r.b)) { using (Graphics g = Graphics.FromImage(b)) { IntPtr dc = g.GetHdc(); PrintWindow(w, dc, 3); g.ReleaseHdc(dc); }
                HashSet<int> c = new HashSet<int>(); for (int y = 0; y < r.b; y += 7) for (int x = 0; x < r.r; x += 7) c.Add(b.GetPixel(x, y).ToArgb()); colours = c.Count; b.Save(file, System.Drawing.Imaging.ImageFormat.Png); } } catch (Exception e) { bad = e; } });
        t.Start(); t.Join(); if (bad != null) throw bad; return colours;
    }
    public void Dispose() { if (job != IntPtr.Zero) { TerminateJobObject(job, 99); foreach (IntPtr h in handles.Values) CloseHandle(h); CloseHandle(proc); CloseHandle(job); CloseHandle(port); CloseDesktop(desk); job = IntPtr.Zero; } }
}
// A raw sound file (16-bit, two channels): its loudest sample and how much of it is not silence. And two pictures compared.
public static class Compare {
    public static string Sound(string file) { byte[] b = System.IO.File.ReadAllBytes(file); int top = 0; long loud = 0, n = b.Length / 2;
        for (int i = 0; i < n; i++) { int v = Math.Abs((int)BitConverter.ToInt16(b, i * 2)); if (v > top) top = v; if (v > 100) loud++; }
        return "not silent " + (n == 0 ? 0 : 100 * loud / n) + "% of " + (n / 2 / 44100) + " s, loudest " + 100 * top / 32768 + "% of full"; }
    // Pixels in a hundred that differ (without the lowest lines: a stopped game says its frame number there)
    public static int Pictures(string a, string b) { using (Bitmap x = new Bitmap(a)) using (Bitmap y = new Bitmap(b)) { if (x.Size != y.Size) return 100; int d = 0, h = x.Height - 16, n = x.Width * h;
        for (int j = 0; j < h; j++) for (int i = 0; i < x.Width; i++) if (x.GetPixel(i, j) != y.GetPixel(i, j)) d++; return d == 0 ? 0 : Math.Max(1, 100 * d / n); } }
}
'@

$results = New-Object System.Collections.Generic.List[object]
function Result([string]$case, [bool]$ok, [string]$detail) { $results.Add([pscustomobject]@{ Case = $case; Result = $(if ($ok) { 'pass' } else { 'FAIL' }); Detail = $detail }); Write-Host ("{0,-5} {1} | {2}" -f $(if ($ok) { 'pass' } else { 'FAIL' }), $case, $detail) }
# Only Windows itself is on PATH, as on a PC without developer tools
function EnvBlock([hashtable]$more) {
    $e = [Collections.Generic.SortedDictionary[string, string]]::new([StringComparer]::OrdinalIgnoreCase)
    foreach ($n in 'SystemRoot', 'SystemDrive', 'windir', 'USERPROFILE', 'APPDATA', 'LOCALAPPDATA', 'TEMP', 'TMP', 'USERNAME', 'COMPUTERNAME', 'NUMBER_OF_PROCESSORS', 'PROCESSOR_ARCHITECTURE') { $v = [Environment]::GetEnvironmentVariable($n); if ($v) { $e[$n] = $v } }
    $e['PATH'] = "$env:SystemRoot\System32;$env:SystemRoot"; $e['NGL_NO_COVERS'] = '1'; $e['SDL_AUDIODRIVER'] = 'disk'
    foreach ($k in $more.Keys) { $e[$k] = [string]$more[$k] }
    (($e.GetEnumerator() | ForEach-Object { "$($_.Key)=$($_.Value)" }) -join "`0") + "`0`0"
}
function NewCopy([string]$name) {
    $d = "$Out\$name"; New-Item -ItemType Directory $d | Out-Null; Get-ChildItem -LiteralPath $Package | Where-Object { $_.Name -notin 'runtime', 'engines' } | Copy-Item -Destination $d -Recurse
    # The engines are 540 MB and only read here: every copy shares them by hard links. On another drive, where that cannot be, they are left out
    if ((Test-Path -LiteralPath "$Package\engines") -and [IO.Path]::GetPathRoot((Resolve-Path -LiteralPath $Package).ProviderPath) -eq [IO.Path]::GetPathRoot((Resolve-Path -LiteralPath $d).ProviderPath)) {
        $from = (Resolve-Path -LiteralPath $Package).ProviderPath.TrimEnd('\')
        foreach ($f in Get-ChildItem -LiteralPath "$from\engines" -Recurse -File) { $to = $d + $f.FullName.Substring($from.Length); [void][IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($to)); if (-not [HiddenRun]::CreateHardLink($to, $f.FullName, [IntPtr]::Zero)) { throw "cannot link $to" } }
    }
    # The modules of the games under test only: every copy with all of them would be hundreds of megabytes
    New-Item -ItemType Directory "$d\runtime" | Out-Null; $mine = @($Zips | ForEach-Object { $Games[[IO.Path]::GetFileNameWithoutExtension($_).ToLower()].Module })
    Get-ChildItem -LiteralPath "$Package\runtime" | Where-Object { $_.Name -notlike 'ag-*.dll' -or $_.Name -in $mine } | Copy-Item -Destination "$d\runtime"
    Get-ChildItem -LiteralPath $d | Where-Object { $_.Name -eq 'user' -or $_.Name -like 'check*.log' -or $_.Name -like 'smoke*.log' } | Remove-Item -Recurse   # a pilot folder's own traces, in the copy only
    New-Item -ItemType Directory -Force "$d\games", "$d\user\config\neogeo-launcher" | Out-Null
    [IO.File]::WriteAllText("$d\user\config\neogeo-launcher\launcher.ini", "covers=0`nauto_check_updates=0`nfullscreen=0`n"); $d
}
function Start-Launcher([string]$dir, [hashtable]$more) { [HiddenRun]::new("$dir\arcade-launcher.exe", '', $dir, (EnvBlock $more)) }
$VK = @{ Enter = 0x0D; Esc = 0x1B; F1 = 0x70; P = 0x50; O = 0x4F; F5 = 0x74; F9 = 0x78; F12 = 0x7B; Coin = 0x35; Start = 0x31; Left = 0x25; Up = 0x26; Right = 0x27; Down = 0x28; A = 0x41; Z = 0x5A }
$foreign = { param($run) @($run.Programs() | Where-Object { $_ -notlike '*\arcade-launcher.exe' -and $_ -notlike '*\System32\conhost.exe' }) }

# The game's own screenshot (F12: the arcade picture, exactly); its file
function Shot($r, $w, [string]$keep) {
    $n = @(Get-ChildItem -LiteralPath "$keep\screenshots" -ErrorAction SilentlyContinue).Count; $r.Key($w, $VK.F12, 60)
    for ($i = 0; $i -lt 30; $i++) { $r.Wait(100); $f = @(Get-ChildItem -LiteralPath "$keep\screenshots" -ErrorAction SilentlyContinue | Sort-Object LastWriteTime); if ($f.Count -gt $n) { $r.Wait(1000); return $f[-1].FullName } }   # (named by the second: never two in one)
    return ''
}
function Lines([string]$file) { if (Test-Path -LiteralPath $file) { @(Get-Content -LiteralPath $file -Encoding UTF8) } else { @() } }
# --- 03: what the library says about each input. Every launcher runs at the same time, in its own folder ---
function Test-Inputs([string]$Zip) {
    $id = [IO.Path]::GetFileNameWithoutExtension($Zip).ToLower(); $name = $Games[$id].Name; $module = $Games[$id].Module
    $src = New-Item -ItemType Directory "$Out\$id inputs"
    function Edit([string]$to, [scriptblock]$change) { Copy-Item -LiteralPath $Zip $to; $z = [IO.Compression.ZipFile]::Open($to, 'Update'); try { & $change $z } finally { $z.Dispose() } }
    foreach ($n in 'incomplete', 'wrong', 'damaged', 'notzip') { New-Item -ItemType Directory "$src\$n" | Out-Null }
    $big = { param($z) $z.Entries | Sort-Object Length -Descending | Select-Object -First 1 }
    Edit "$src\incomplete\$id.zip" { param($z) (& $big $z).Delete() }
    Edit "$src\wrong\$id.zip" { param($z) $e = & $big $z; $n = $e.FullName; $s = $e.Open(); $m = New-Object IO.MemoryStream; $s.CopyTo($m); $s.Dispose(); $b = $m.ToArray(); $b[1000] = $b[1000] -bxor 0x55; $e.Delete(); $w = $z.CreateEntry($n).Open(); $w.Write($b, 0, $b.Length); $w.Dispose() }
    $b = [IO.File]::ReadAllBytes($Zip); for ($i = [int]($b.Length / 2); $i -lt [int]($b.Length / 2) + 64; $i++) { $b[$i] = $b[$i] -bxor 0xFF }; [IO.File]::WriteAllBytes("$src\damaged\$id.zip", $b)
    [IO.File]::WriteAllText("$src\notzip\$id.zip", 'not an archive')
    $cases = @(
        @{ n = 'no ZIP'; files = @(); want = 'none' },
        @{ n = 'incomplete ZIP (one part taken out)'; files = @("$src\incomplete\$id.zip"); want = 'missing' },
        @{ n = 'wrong revision (one part differs)'; files = @("$src\wrong\$id.zip"); want = 'missing' },
        @{ n = 'damaged ZIP (bytes changed)'; files = @("$src\damaged\$id.zip"); want = 'missing' },
        @{ n = 'not a ZIP at all'; files = @("$src\notzip\$id.zip"); want = 'missing' },
        @{ n = 'missing runtime module'; files = @($Zip); want = 'missing'; module = $false },
        @{ n = 'complete ZIP'; files = @($Zip); want = 'ready' },
        @{ n = 'the same ZIP twice (its own name and a renamed copy)'; files = @($Zip); twice = $true; want = 'ready' },
        @{ n = 'broken copy beside a complete one'; files = @("$src\incomplete\$id.zip"); twice = $true; want = 'ready' }
    )
    $i = 0
    foreach ($c in $cases) {
        $c.dir = NewCopy "$id input $((++$i)) with spaces"; $c.list = "$($c.dir)\list.txt"
        foreach ($f in $c.files) { Copy-Item -LiteralPath $f "$($c.dir)\games\$id.zip" }
        if ($c.twice) { New-Item -ItemType Directory "$($c.dir)\games\second copy" | Out-Null; Copy-Item -LiteralPath $Zip "$($c.dir)\games\second copy\my old game.zip" }
        if ($c.module -eq $false) { Remove-Item -LiteralPath "$($c.dir)\runtime\$module" }
        $c.run = Start-Launcher $c.dir @{ NGL_GUI_TEST_LIST = $c.list; NGL_GUI_SHOT = "$($c.dir)\library.bmp@6000" }
    }
    foreach ($c in $cases) {
        $code = $c.run.WaitExit($c.run.Pid, 30000); $l = Lines $c.list
        $ready = @($l | Where-Object { $_ -like "cps`t$name*" }).Count; $miss = @($l | Where-Object { $_ -like "missing`t$name*" })
        $ok = $code -eq 0 -and @($l | Where-Object { $_ -like "note`t*" }).Count -eq 1 -and $(switch ($c.want) { 'none' { $ready -eq 0 -and -not $miss } 'missing' { $ready -eq 0 -and $miss.Count -eq 1 } 'ready' { $ready -eq 1 -and -not $miss } })
        Result "03 ${id}: $($c.n)" $ok "ready entries $ready$(if ($miss) { ', needs: ' + ($miss[0] -split "`t")[2] }), exit $code"
        $c.run.Dispose()
    }
    # Put right: the incomplete copy replaced while the launcher is open, and the module put back; found again by itself / after a restart
    $a = $cases[1]; $r = Start-Launcher $a.dir @{ NGL_GUI_TEST_LIST = $a.list; NGL_GUI_SHOT = "$($a.dir)\library2.bmp@11000" }
    $m = $cases[5]; Copy-Item -LiteralPath "$Package\runtime\$module" "$($m.dir)\runtime\"; $r2 = Start-Launcher $m.dir @{ NGL_GUI_TEST_LIST = $m.list; NGL_GUI_SHOT = "$($m.dir)\library2.bmp@5000" }
    $r.Wait(4500); $before = @(Lines $a.list | Where-Object { $_ -like "missing`t$name*" }).Count
    Remove-Item -LiteralPath "$($a.dir)\games\$id.zip"; Copy-Item -LiteralPath $Zip "$($a.dir)\games\$id.zip"
    $code = $r.WaitExit($r.Pid, 30000); $l = Lines $a.list
    Result "03 ${id}: incomplete ZIP replaced by the complete one, launcher open" ($code -eq 0 -and $before -eq 1 -and @($l | Where-Object { $_ -like "cps`t$name*" }).Count -eq 1 -and -not @($l | Where-Object { $_ -like 'missing*' })) "Missing before: $before; after: $(@($l | Where-Object { $_ -like "cps`t$name*" }).Count) ready; exit $code"
    $code = $r2.WaitExit($r2.Pid, 30000); $l = Lines $m.list
    Result "03 ${id}: runtime module put back, launcher restarted" ($code -eq 0 -and @($l | Where-Object { $_ -like "cps`t$name*" }).Count -eq 1) "$(@($l | Where-Object { $_ -like "cps`t$name*" }).Count) ready; exit $code"
    $r.Dispose(); $r2.Dispose()
    # The worker checks again by itself, whatever the library said
    $d = $cases[6].dir; $bad = [ordered]@{ 'incomplete' = "$src\incomplete\$id.zip"; 'wrong revision' = "$src\wrong\$id.zip"; 'absent' = "$src\none\$id.zip" }
    foreach ($k in $bad.Keys) { $w = [HiddenRun]::new("$d\arcade-launcher.exe", " --ag-cps test $id `"$($bad[$k])`"", $d, (EnvBlock @{})); $code = $w.WaitExit($w.Pid, 20000); Result "03 ${id}: started directly with a ZIP that is $k" ($code -eq 3) "exit $code (3 = refused before the module is loaded)"; $w.Dispose() }
}

# --- 04A.1-F: checked once in the background, known after a restart, and checked again when the ZIP, the runtime or the index is another one ---
function Test-Prepare([string]$Zip) {
    $id = [IO.Path]::GetFileNameWithoutExtension($Zip).ToLower(); $name = $Games[$id].Name; $module = $Games[$id].Module
    $dir = NewCopy "$id prepare with spaces"; $games = "$dir\games"; $file = "$games\$id.zip"; $dll = "$dir\runtime\$module"; $index = "$dir\user\cache\neogeo-launcher\library_ready.tsv"
    $bytes = [IO.File]::ReadAllBytes($Zip); $good = [IO.File]::ReadAllBytes($dll); $script:turn = 0
    $say = { param($l) if (@($l | Where-Object { $_ -like "cps`t$name*" }).Count -eq 1 -and -not @($l | Where-Object { $_ -like 'missing*' -or $_ -like 'checking*' })) { 'ready' } elseif ($m = @($l | Where-Object { $_ -like "missing`t$name*" })) { 'needs ' + ($m[0] -split "`t")[2] } else { 'none' } }
    # One start of the launcher: what it says, and how many programs it started to look at the runtime
    $start = { param($more) $list = "$dir\list$((++$script:turn)).txt"; $e = @{ NGL_GUI_TEST_LIST = $list; NGL_GUI_SHOT = "$dir\library$script:turn.bmp@4500" }; foreach ($k in $more.Keys) { $e[$k] = $more[$k] }
        $r = Start-Launcher $dir $e; $code = $r.WaitExit($r.Pid, 30000); $o = @{ say = (& $say (Lines $list)); looked = $r.Pids().Count - 1; code = $code; lines = (Lines $list) }; $r.Dispose(); $o }
    $tell = { param($what, $o, $want, $looked) Result "F ${id}: $what" ($o.code -eq 0 -and $o.say -eq $want -and $o.looked -eq $looked) "$($o.say); runtime looked at $($o.looked) times; exit $($o.code)" }

    [IO.File]::WriteAllBytes($file, $bytes)
    & $tell 'first start: checked in the background, then Ready' (& $start @{}) 'ready' 1
    Result "F ${id}: what was found is saved" (@(Lines $index).Count -eq 3) "$(@(Lines $index).Count) lines"
    & $tell 'restart: Ready from the saved index' (& $start @{}) 'ready' 0
    [IO.File]::WriteAllText($index, "not an index`n"); & $tell 'damaged index: checked again' (& $start @{}) 'ready' 1
    [IO.File]::WriteAllText($dll, 'not a module'); & $tell 'runtime module damaged: not Ready, no Windows message' (& $start @{}) 'needs Arcade Games runtime' 1
    [IO.File]::WriteAllBytes($dll, $good); & $tell 'runtime module put right: Ready again' (& $start @{}) 'ready' 1
    # Add folder with two more copies of the game: still one entry, and nothing is taken away from it
    $more = New-Item -ItemType Directory "$Out\$id more copies\inside"; Copy-Item -LiteralPath $Zip "$more\$id.zip"; Copy-Item -LiteralPath $Zip "$more\renamed.zip"
    $o = & $start @{ NGL_GUI_TEST_ADD_DIR = ("$Out\$id more copies" -replace '\\', '/') + '@1500' }
    $added = @(Lines "$dir\user\config\neogeo-launcher\launcher.ini" | Where-Object { $_ -like "rom_dir=*$id more copies" }).Count
    Result "F ${id}: Add folder with two more copies: one entry" ($o.code -eq 0 -and $o.say -eq 'ready' -and $added -eq 1) "$($o.say); folder in the settings: $added; exit $($o.code)"

    # The launcher stays open: the file is written over where it is (the folder does not change), and put right again
    $list = "$dir\open.txt"; Remove-Item -LiteralPath "$Out\$id more copies" -Recurse; $r = Start-Launcher $dir @{ NGL_GUI_TEST_LIST = $list }
    try {
        $lib = $r.WaitWindow($r.Pid, 15000); $r.Wait(3000); $said = @(& $say (Lines $list))
        [IO.File]::WriteAllBytes($file, $bytes[0..([int]($bytes.Length / 2))]); $r.Wait(4000); $said += & $say (Lines $list)
        [IO.File]::WriteAllBytes($file, $bytes); $r.Wait(4000); $said += & $say (Lines $list)
        Result "F ${id}: ZIP written over while the launcher is open, then put right" (($said -join ', ') -eq "ready, needs undamaged $id.zip, ready") ($said -join ', ')
        $r.Close($lib); [void]$r.WaitExit($r.Pid, 10000)
    } finally { $r.Dispose() }

    # Play pressed while the first check still runs: the game starts by itself when it is done
    Remove-Item -LiteralPath $index; $list = "$dir\early.txt"; $r = Start-Launcher $dir @{ NGL_GUI_TEST_LIST = $list; NGL_GUI_TEST_SLOW_CHECK = '5000' }
    try {
        $lib = $r.WaitWindow($r.Pid, 15000); $r.Wait(1500); $early = @(Lines $list | Where-Object { $_ -like "checking`t$name*" }).Count; $r.Key($lib, $VK.Enter, 80); $r.Wait(700); $before = $r.Pids().Count
        $game = 0; $title = ''; for ($i = 0; $i -lt 60 -and -not $game; $i++) { $r.Wait(200); foreach ($k in $r.Pids()) { if ($k -ne $r.Pid -and $r.Exit($k) -lt 0 -and ($w = $r.Window($k)) -ne [IntPtr]::Zero) { $game = $k; $title = $r.Title($w) } } }
        if ($game) { $r.Wait(3000); $r.Close($w); $code = $r.WaitExit($game, 10000) } else { $code = -1 }
        Result "F ${id}: Play pressed during the first check: starts by itself after it" ($early -eq 1 -and $before -eq 1 -and $title -like "*$name*" -and $code -eq 0) "said to be checking: $early; then window '$title', exit $code"
        $r.Wait(1500); $r.Close($lib); [void]$r.WaitExit($r.Pid, 10000)
    } finally { $r.Dispose() }

    # Damaged inside with the same size, date and list of parts: the index cannot see it, the check before every start does
    $date = (Get-Item -LiteralPath $file).LastWriteTimeUtc; $broken = [byte[]]$bytes.Clone(); $at = [int]($bytes.Length / 2); for ($i = $at; $i -lt $at + 64; $i++) { $broken[$i] = $broken[$i] -bxor 0xFF }
    [IO.File]::WriteAllBytes($file, $broken); (Get-Item -LiteralPath $file).LastWriteTimeUtc = $date; $list = "$dir\refused.txt"; $r = Start-Launcher $dir @{ NGL_GUI_TEST_LIST = $list }
    try {
        $lib = $r.WaitWindow($r.Pid, 15000); $r.Wait(3000); $said = @(& $say (Lines $list)); $r.Key($lib, $VK.Enter, 80); $r.Wait(1500)
        $game = @($r.Pids() | Where-Object { $_ -ne $r.Pid -and $r.Exit($_) -lt 0 }) | Select-Object -First 1; $code = -1
        if ($game) { $w = $r.WaitWindow($game, 5000); $said += "message '$($r.Title($w))'"; $r.Close($w); $code = $r.WaitExit($game, 5000) }; $r.Wait(3500); $said += & $say (Lines $list)
        [void]$r.Picture($lib, "$Out\$id refused.png")
        Result "F ${id}: damaged ZIP that keeps its date: refused at the start, then not Ready" ($code -eq 3 -and $said[0] -eq 'ready' -and $said[-1] -eq "needs undamaged $id.zip") "$($said -join ', '); exit $code (3 = refused before the module is loaded)"
        $r.Close($lib); [void]$r.WaitExit($r.Pid, 10000)
    } finally { $r.Dispose() }
}

# --- 02: import once, play, F1, Resume, save, load, leave; then the same launcher twice more, Play straight away ---
function Test-Play([string]$Zip) {
    $id = [IO.Path]::GetFileNameWithoutExtension($Zip).ToLower(); $name = $Games[$id].Name; $module = $Games[$id].Module
    $dir = NewCopy "$id play test with spaces"; $own = New-Item -ItemType Directory "$Out\$id own games"; Copy-Item -LiteralPath $Zip "$own\$id.zip"; $mine = "$own\$id.zip"
    $keep = "$dir\user\config\neogeo-launcher\cps\$id"; $ini = "$dir\user\config\neogeo-launcher\launcher.ini"; $hash = (Get-FileHash -LiteralPath $mine).Hash
    foreach ($turn in 1..3) {
        $say = @('', 'first play', 'restart 1', 'restart 2')[$turn]; $pic = "$Out\$id play$turn"; $list = "$dir\list$turn.txt"; $snd = "$Out\$id sound$turn.raw"
        $more = @{ NGL_GUI_TEST_LIST = $list; SDL_AUDIO_DISK_OUTPUT_FILE = $snd; SDL_AUDIO_DISK_FILE = $snd; SDL_DISKAUDIOFILE = $snd }
        if ($turn -eq 1) { $more.NGL_GUI_TEST_ADD_FILES = ($mine -replace '\\', '/') + '@1500' }   # the same import as + Add games, once
        if ($turn -eq 3) { $more.SDL_GPU_DRIVER = 'none'; $more.SDL_RENDER_DRIVER = 'software' }   # as on a PC without Vulkan: the game's fallback (Windows can copy such a window: play3_*.png)
        $clock = [Diagnostics.Stopwatch]::StartNew(); $r = Start-Launcher $dir $more
        try {
            $lib = $r.WaitWindow($r.Pid, 15000); $r.Wait(5000); $l = Lines $list
            Result "02 ${id}, ${say}: one ready entry$(if ($turn -gt 1) { ', no import' })" (@($l | Where-Object { $_ -like "cps`t$name*" }).Count -eq 1 -and -not @($l | Where-Object { $_ -like 'missing*' })) (($l | Where-Object { $_ -like "cps`t*" } | ForEach-Object { ($_ -split "`t")[1] + ', game program: ' + $(if (($_ -split "`t")[2]) { ($_ -split "`t")[2] } else { 'none' }) }) -join '; ')
            [void]$r.Picture($lib, "${pic}_library.png")
            $r.Key($lib, $VK.Enter, 80); $r.Wait(2500); $kids = @($r.Pids() | Where-Object { $_ -ne $r.Pid -and $r.Exit($_) -lt 0 })
            $game = 0; $w = [IntPtr]::Zero; foreach ($k in $kids) { $x = $r.WaitWindow($k, 8000); if ($x -ne [IntPtr]::Zero) { $game = $k; $w = $x } }
            if (-not $game) { Result "02 ${id}, ${say}: Play opens the game" $false "no game window; $((Lines "$keep\game.log") -join ' / ')"; [void]$r.Picture($lib, "${pic}_failed.png"); continue }
            Result "02 ${id}, ${say}: Play opens the game" $true "window '$($r.Title($w))'"
            $r.Wait($Games[$id].Boot)
            for ($i = 0; $i -lt 3; $i++) { $r.Key($w, $VK.Coin, 120); $r.Wait(400) }
            $title = Shot $r $w $keep
            $r.Key($w, $VK.Start, 120); $r.Wait(1500); $r.Key($w, $VK.Start, 120); $r.Wait(2500); $r.Key($w, $VK.A, 120)
            $n = [int](($(if ($turn -eq 1) { $PlaySeconds } else { [math]::Min(4, $PlaySeconds) })) / 1.5)
            for ($i = 0; $i -lt $n; $i++) { $r.Key($w, $VK.Right, 700); $r.Key($w, $VK.A, 100); $r.Wait(150); $r.Key($w, $VK.A, 100); $r.Wait(450) }
            $seen = if ($turn -eq 3) { $r.Picture($w, "${pic}_playing.png") } else { 0 }; $one = Shot $r $w $keep; $r.Key($w, $VK.Right, 600); $two = Shot $r $w $keep
            $diff = if ($one -and $two) { [Compare]::Pictures($one, $two) } else { -1 }
            $past = if ($title -and $one) { [Compare]::Pictures($title, $one) } else { -1 }   # (a title that only blinks is not play)
            Result "02 ${id}, ${say}: the game is played, past its title" ($r.Exit($game) -lt 0 -and $diff -gt 0 -and $past -ge 40) "$past% differs from the title; $diff% changed in about 2 s"
            if ($turn -eq 1) {
                # Stopped, kept, one frame on: the picture A. Played on: B. Back to what was kept, one frame on: must be A again
                $r.Key($w, $VK.P, 60); $r.Wait(300); $r.Key($w, $VK.F5, 60); $r.Wait(700); $r.Key($w, $VK.O, 60); $r.Wait(300); $a = Shot $r $w $keep
                $state = @(Get-ChildItem -LiteralPath $keep -Filter 'state*.bin'); $r.Key($w, $VK.P, 60); $r.Key($w, $VK.Left, 1500); $r.Key($w, $VK.P, 60); $r.Wait(300); $b = Shot $r $w $keep
                $r.Key($w, $VK.F9, 60); $r.Wait(700); $r.Key($w, $VK.O, 60); $r.Wait(300); $c = Shot $r $w $keep; $r.Key($w, $VK.P, 60)
                $moved = if ($a -and $b) { [Compare]::Pictures($a, $b) } else { -1 }; $back = if ($a -and $c) { [Compare]::Pictures($a, $c) } else { -1 }
                Result "02 ${id}: save and load (F5, F9)" ($state.Count -eq 1 -and $moved -gt 0 -and $back -eq 0) "$(if ($state) { $state[0].Name + ', ' + $state[0].Length + ' bytes' }); played on: $moved% differs; loaded: $back% differs from the saved moment"
            }
            $r.Key($w, $VK.F1, 60); $r.Wait(800); if ($turn -eq 3) { $menu = $r.Picture($w, "${pic}_menu.png") }; $a = Shot $r $w $keep; $b = Shot $r $w $keep
            if ($turn -eq 3) { $r.Click($w, 839, 75) } else { $r.Key($w, $VK.F1, 60) }; $r.Wait(700); $r.Key($w, $VK.Right, 800)   # (the menu's own Resume, in the 896x672 window; then a walk: someone standing still can look the same)
            $c = Shot $r $w $keep
            $still = if ($a -and $b) { [Compare]::Pictures($a, $b) } else { -1 }; $on = if ($b -and $c) { [Compare]::Pictures($b, $c) } else { -1 }
            Result "02 ${id}, ${say}: F1 stops the game, $(if ($turn -eq 3) { 'Resume' } else { 'F1 again' }) goes on" ($r.Exit($game) -lt 0 -and $still -eq 0 -and $on -gt 0) "with the menu open $still% changed, after it $on%"
            if ($turn -eq 3) { Result "02 ${id}: the window shows the game and the F1 menu (without Vulkan)" ($seen -gt 20 -and $menu -gt 20) "$seen and $menu colours: play3_playing.png, play3_menu.png" }
            if ($turn -eq 3) { $r.Key($w, $VK.F1, 60); $r.Wait(800); $r.Click($w, 726, 75); [void]$r.Picture($w, "${pic}_quit.png"); $r.Click($w, 726, 75) }   # (asked twice. Not Enter: the real pointer may be over the hidden menu and choose another row)
            else { $r.Close($w) }; $sw = [Diagnostics.Stopwatch]::StartNew(); $code = $r.WaitExit($game, 10000); $left = $sw.ElapsedMilliseconds; $r.Wait(500); $back = $r.Answers($lib, 20000); $r.Wait(1500); [void]$r.Picture($lib, "${pic}_after.png")
            Result "02 ${id}, ${say}: the game ends normally ($(if ($turn -eq 3) { 'F1, Quit, Quit' } else { 'window closed' })), the launcher is still there" ($code -eq 0 -and $r.Exit($r.Pid) -lt 0 -and $back -ge 0 -and $back -lt 3000) "game exit $code after $left ms; the library answers in $back ms"
            $s = if (Test-Path -LiteralPath $snd) { [Compare]::Sound($snd) } else { 'no sound file' }
            Result "02 ${id}, ${say}: sound" ($s -match 'not silent ([1-9]\d*)%') $s
            $other = & $foreign $r
            Result "02 ${id}, ${say}: only the launcher itself runs" ($other.Count -eq 0) $(if ($other) { ($other | ForEach-Object { Split-Path -Leaf $_ }) -join ', ' } else { "$(@($r.Programs() | Where-Object { $_ -like '*\arcade-launcher.exe' }).Count) x arcade-launcher.exe" })
            # The heart (after Play, Continue and Host match), and Settings > Text size > Large (the places are those of the 1280x800 window the launcher opens with)
            if ($turn -eq 1) { $r.Click($lib, 704, 301); $r.Click($lib, 85, 658); $r.Click($lib, 1186, 259); [void]$r.Picture($lib, "${pic}_settings.png") }
            $r.Close($lib); $code = $r.WaitExit($r.Pid, 10000); Result "02 ${id}, ${say}: the launcher closes normally" ($code -eq 0) "exit $code"
            $fav = @(Get-ChildItem -LiteralPath "$dir\user\config\neogeo-launcher\games" -File -ErrorAction SilentlyContinue | Where-Object { (Lines $_.FullName) -contains 'favourite=1' }).Count; $size = @(Lines $ini | Where-Object { $_ -like 'text_size=*' })
            Result "02 ${id}, ${say}: favorite and setting $(if ($turn -eq 1) { 'saved' } else { 'kept' })" ($fav -eq 1 -and $size -contains 'text_size=2') "favorites $fav, $size"
            $st = @(Get-ChildItem -LiteralPath "$dir\user\data\neogeo-launcher\stats" -File -ErrorAction SilentlyContinue)
            Result "02 ${id}, ${say}: history kept" ($st.Count -ge 1) (($st | ForEach-Object { $_.Name + ': ' + ((Lines $_.FullName) -join ' ') }) -join '; ')
        } finally { $r.Dispose(); Write-Host "      ($id $say took $([int]$clock.Elapsed.TotalSeconds) s)"; for ($i = 0; $i -lt 50 -and (Test-Path -LiteralPath $snd); $i++) { Remove-Item -LiteralPath $snd -ErrorAction SilentlyContinue; Start-Sleep -Milliseconds 100 } }
    }
    $i = Lines $ini; Result "02 ${id}: the import is saved once" (@($i | Where-Object { $_ -like "rom_file=*$id.zip" }).Count -eq 1) (($i | Where-Object { $_ -like 'rom_file=*' } | ForEach-Object { Split-Path -Leaf $_ }) -join ', ')
    Result "02 ${id}: your ZIP is unchanged" ((Get-FileHash -LiteralPath $mine).Hash -eq $hash) 'same SHA-256 before and after'
}

# --- 04A.1-C: two games in one launcher. Neither makes the other ready, and one Play after the other opens the right one ---
function Test-Together {
    $path = @{}; foreach ($z in $Zips) { $path[[IO.Path]::GetFileNameWithoutExtension($z).ToLower()] = $z }
    $src = New-Item -ItemType Directory "$Out\together inputs"; $half = "$src\ffight.zip"; Copy-Item -LiteralPath $path.ffight $half
    $z = [IO.Compression.ZipFile]::Open($half, 'Update'); try { ($z.Entries | Sort-Object Length -Descending | Select-Object -First 1).Delete() } finally { $z.Dispose() }
    # A merged ZIP: both games in one file, each in a folder of its own
    $merged = "$src\merged.zip"; $to = [IO.Compression.ZipFile]::Open($merged, 'Create'); try { foreach ($g in 'dino', 'ffight') { $from = [IO.Compression.ZipFile]::OpenRead($path[$g]); try { foreach ($e in $from.Entries) { if (-not $e.Length) { continue }; $i = $e.Open(); $o = $to.CreateEntry("$g/$($e.Name)").Open(); $i.CopyTo($o); $o.Dispose(); $i.Dispose() } } finally { $from.Dispose() } } } finally { $to.Dispose() }
    $cases = @(
        @{ n = 'both complete'; put = @{ 'dino.zip' = $path.dino; 'ffight.zip' = $path.ffight }; dino = 'ready'; ffight = 'ready' },
        @{ n = 'Final Fight incomplete'; put = @{ 'dino.zip' = $path.dino; 'ffight.zip' = $half }; dino = 'ready'; ffight = 'missing' },
        @{ n = 'module of Final Fight missing'; put = @{ 'dino.zip' = $path.dino; 'ffight.zip' = $path.ffight }; gone = 'ffight'; dino = 'ready'; ffight = 'missing' },
        @{ n = 'module of Cadillacs missing'; put = @{ 'dino.zip' = $path.dino; 'ffight.zip' = $path.ffight }; gone = 'dino'; dino = 'missing'; ffight = 'ready' },
        @{ n = 'Final Fight in a file named dino.zip'; put = @{ 'dino.zip' = $path.ffight }; dino = 'none'; ffight = 'ready' },
        @{ n = 'both games in one ZIP'; put = @{ 'merged.zip' = $merged }; dino = 'ready'; ffight = 'ready' }
    )
    $i = 0
    foreach ($c in $cases) {
        $c.dir = NewCopy "together $((++$i))"; $c.list = "$($c.dir)\list.txt"; foreach ($f in $c.put.Keys) { Copy-Item -LiteralPath $c.put[$f] "$($c.dir)\games\$f" }
        if ($c.gone) { Remove-Item -LiteralPath "$($c.dir)\runtime\$($Games[$c.gone].Module)" }
        $c.run = Start-Launcher $c.dir @{ NGL_GUI_TEST_LIST = $c.list; NGL_GUI_SHOT = "$($c.dir)\library.bmp@6000" }
    }
    foreach ($c in $cases) {
        $code = $c.run.WaitExit($c.run.Pid, 30000); $l = Lines $c.list; $c.run.Dispose(); $ok = $code -eq 0; $said = @()
        foreach ($g in 'dino', 'ffight') {
            $have = @($l | Where-Object { $_ -like "cps`t$($Games[$g].Name)*" }).Count; $miss = @($l | Where-Object { $_ -like "missing`t$($Games[$g].Name)*" }).Count
            $is = if ($have -eq 1 -and $miss -eq 0) { 'ready' } elseif ($have -eq 0 -and $miss -eq 1) { 'missing' } elseif ($have + $miss -eq 0) { 'none' } else { "$have ready and $miss missing" }
            $ok = $ok -and $is -eq $c[$g]; $said += "$($Games[$g].Name): $is"
        }
        Result "03 together: $($c.n)" $ok "$($said -join ', '); exit $code"
    }
    $d = $cases[0].dir
    foreach ($x in @(@{ a = "test dino `"$($path.ffight)`""; want = 3; n = 'Cadillacs with the ZIP of Final Fight' }, @{ a = "test ffight `"$($path.dino)`""; want = 3; n = 'Final Fight with the ZIP of Cadillacs' }, @{ a = "test other `"$($path.dino)`""; want = 2; n = 'a game that is not on the list' })) {
        $w = [HiddenRun]::new("$d\arcade-launcher.exe", " --ag-cps $($x.a)", $d, (EnvBlock @{})); $code = $w.WaitExit($w.Pid, 20000); Result "03 together: started directly, $($x.n)" ($code -eq $x.want) "exit $code ($($x.want) = refused)"; $w.Dispose()
    }
    foreach ($way in 0, 5) { $d = $cases[$way].dir; $say = @{ 0 = 'from the same library'; 5 = 'from one ZIP' }[$way]; $snd = "$Out\together$way.raw"; $r = Start-Launcher $d @{ SDL_AUDIO_DISK_OUTPUT_FILE = $snd; SDL_AUDIO_DISK_FILE = $snd; SDL_DISKAUDIOFILE = $snd }
    try {
        $lib = $r.WaitWindow($r.Pid, 15000); $r.Wait(5000); $opened = @()
        foreach ($turn in 1..2) {
            if ($turn -eq 2) { $r.Key($lib, $VK.Right, 80); $r.Wait(600) }; [void]$r.Picture($lib, "$Out\together$way library$turn.png")
            $r.Key($lib, $VK.Enter, 80); $r.Wait(2500); $game = @($r.Pids() | Where-Object { $_ -ne $r.Pid -and $r.Exit($_) -lt 0 }) | Select-Object -First 1
            if (-not $game) { $opened += 'none'; continue }; $w = $r.WaitWindow($game, 8000); $opened += $r.Title($w); $r.Wait(4000); $r.Close($w); $opened[-1] += " (exit $($r.WaitExit($game, 10000)))"; $r.Wait(2500)
        }
        Result "02 together: each game played $say, one after the other" (@($opened | Where-Object { $_ -like '*Cadillacs*(exit 0)' }).Count -eq 1 -and @($opened | Where-Object { $_ -like '*Final Fight*(exit 0)' }).Count -eq 1) ($opened -join '; ')
        $other = & $foreign $r; Result "02 together: only the launcher itself runs, $say" ($other.Count -eq 0) "$(@($r.Programs()).Count) programs"
        $r.Close($lib); $code = $r.WaitExit($r.Pid, 10000); Result "02 together: the launcher closes normally, $say" ($code -eq 0) "exit $code"
    } finally { $r.Dispose(); for ($i = 0; $i -lt 50 -and (Test-Path -LiteralPath $snd); $i++) { Remove-Item -LiteralPath $snd -ErrorAction SilentlyContinue; Start-Sleep -Milliseconds 100 } } }
}

$os = Get-ItemProperty 'HKLM:\SOFTWARE\Microsoft\Windows NT\CurrentVersion'
$info = if (Test-Path -LiteralPath "$Package\build.txt") { (Lines "$Package\build.txt") -join '; ' } else { 'no build.txt' }
Write-Host "Package: $info"; Write-Host "Windows: build $($os.CurrentBuild).$($os.UBR), $($os.DisplayVersion)"
foreach ($z in $Zips) {
    if ($Only -in 'all', 'inputs') { Test-Inputs $z }
    if ($Only -in 'all', 'prepare') { Test-Prepare $z }
    if ($Only -in 'all', 'play') { Test-Play $z }
}
if (@($Zips | Where-Object { [IO.Path]::GetFileName($_) -in 'dino.zip', 'ffight.zip' }).Count -eq 2 -and $Only -in 'all', 'together') { Test-Together }
$fails = @($results | Where-Object { $_.Result -ne 'pass' }).Count
$md = @("Build: $info", "Windows: build $($os.CurrentBuild).$($os.UBR) ($($os.DisplayVersion))", '', '| Case | Result | Detail |', '|---|---|---|') + @($results | ForEach-Object { "| $($_.Case) | $($_.Result) | $($_.Detail -replace '\|', '/') |" })
[IO.File]::WriteAllLines("$Out\results.md", [string[]]$md)
Write-Host "$($results.Count - $fails) of $($results.Count) passed. Table: $Out\results.md"
exit ([int]($fails -gt 0))
