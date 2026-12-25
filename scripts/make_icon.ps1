# Draws the logo of Arcade Games (the slanted red AG that the launcher shows at its top left, gui.cpp "Slanted AG mark", on
# its dark jade) and writes it everywhere a program or a window takes its icon from: the launcher, and every game.
#   powershell -ExecutionPolicy Bypass -File scripts\make_icon.ps1
param([string]$Root = (Split-Path -Parent $PSScriptRoot))
Add-Type -AssemblyName System.Drawing

function New-Logo([int]$size) {
    $bmp = New-Object Drawing.Bitmap $size, $size, ([Drawing.Imaging.PixelFormat]::Format32bppArgb)
    $g = [Drawing.Graphics]::FromImage($bmp); $g.SmoothingMode = 'AntiAlias'; $g.PixelOffsetMode = 'HighQuality'; $g.Clear([Drawing.Color]::Transparent)
    $d = [single]($size * 0.36); $e = [single]($size - $d)
    $tile = New-Object Drawing.Drawing2D.GraphicsPath
    $tile.AddArc(0, 0, $d, $d, 180, 90); $tile.AddArc($e, 0, $d, $d, 270, 90); $tile.AddArc($e, $e, $d, $d, 0, 90); $tile.AddArc(0, $e, $d, $d, 90, 90); $tile.CloseFigure()
    $g.FillPath((New-Object Drawing.SolidBrush ([Drawing.Color]::FromArgb(255, 14, 23, 19))), $tile)
    # The mark's own points (x 18 to 65, y 22 to 49), as wide as the tile allows; in the small sizes a little wider and taller
    $wide = $(if ($size -le 32) { 0.88 } else { 0.78 }) * $size; $k = $wide / 47; $tall = $k * $(if ($size -le 32) { 1.2 } else { 1.1 })
    $x0 = $size / 2 - 41.5 * $k; $y0 = $size / 2 - 35.5 * $tall
    $red = New-Object Drawing.SolidBrush ([Drawing.Color]::FromArgb(255, 243, 51, 64)); $all = New-Object Drawing.Drawing2D.GraphicsPath; $all.FillMode = 'Winding'
    $quad = { param($p) $pts = New-Object 'Drawing.PointF[]' 4; for ($i = 0; $i -lt 4; $i++) { $pts[$i] = New-Object Drawing.PointF ([single]($x0 + $p[2 * $i] * $k)), ([single]($y0 + $p[2 * $i + 1] * $tall)) }; $all.AddPolygon($pts) }
    $bar = { param($x, $y, $w, $h) & $quad @($x, $y, ($x + $w), $y, ($x + $w - $h * .2), ($y + $h), ($x - $h * .2), ($y + $h)) }
    & $quad @(18, 49, 34, 22, 41, 22, 25, 49)
    & $bar 36 22 6 27; & $bar 29 38 9 5
    & $bar 45 22 20 6; & $bar 45 22 6 27; & $bar 41 43 19 6; & $bar 51 33 11 5; & $bar 56 33 6 16
    $g.FillPath($red, $all); $g.Dispose(); $bmp
}
function Get-Png([int]$size) { $b = New-Logo $size; $m = New-Object IO.MemoryStream; $b.Save($m, [Drawing.Imaging.ImageFormat]::Png); $b.Dispose(); , $m.ToArray() }
function Get-Dib([int]$size) {   # a 32-bit picture as an .ico keeps it: header, rows from the bottom up (BGRA), then an empty mask
    $b = New-Logo $size; $m = New-Object IO.MemoryStream; $w = New-Object IO.BinaryWriter $m
    $w.Write([int]40); $w.Write([int]$size); $w.Write([int]($size * 2)); $w.Write([int16]1); $w.Write([int16]32); for ($i = 0; $i -lt 6; $i++) { $w.Write([int]0) }
    for ($y = $size - 1; $y -ge 0; $y--) { for ($x = 0; $x -lt $size; $x++) { $p = $b.GetPixel($x, $y); $w.Write([byte]$p.B); $w.Write([byte]$p.G); $w.Write([byte]$p.R); $w.Write([byte]$p.A) } }
    $w.Write((New-Object byte[] ([int]([Math]::Ceiling($size / 32.0) * 4) * $size))); $w.Flush(); $b.Dispose(); , $m.ToArray()
}

$sizes = 16, 20, 24, 32, 40, 48, 64, 256; $images = New-Object System.Collections.ArrayList
foreach ($s in $sizes) { if ($s -ge 256) { [void]$images.Add((Get-Png $s)) } else { [void]$images.Add((Get-Dib $s)) } }
$m = New-Object IO.MemoryStream; $w = New-Object IO.BinaryWriter $m
$w.Write([int16]0); $w.Write([int16]1); $w.Write([int16]$sizes.Count); $at = 6 + 16 * $sizes.Count
for ($i = 0; $i -lt $sizes.Count; $i++) {
    $w.Write([byte]($sizes[$i] % 256)); $w.Write([byte]($sizes[$i] % 256)); $w.Write([int16]0); $w.Write([int16]1); $w.Write([int16]32); $w.Write([int]$images[$i].Length); $w.Write([int]$at); $at += $images[$i].Length
}
foreach ($i in $images) { $w.Write([byte[]]$i) }
$w.Flush(); $ico = $m.ToArray()
[IO.File]::WriteAllBytes("$Root\neogeo-launcher\packaging\windows\arcade-launcher.ico", $ico)
[IO.File]::WriteAllBytes("$Root\cps2recomp\assets\icon\icon.ico", $ico)
$png = Get-Png 256
[IO.File]::WriteAllBytes("$Root\share_files\arcade-launcher-logo.png", $png)
foreach ($s in 16, 24, 32, 48, 64, 128, 256, 512, 1024) { [IO.File]::WriteAllBytes("$Root\cps2recomp\assets\icon\png\icon-$s.png", (Get-Png $s)) }
# The same for a Mac (PNGs by size) and as a drawing
$m = New-Object IO.MemoryStream; $be = { param($v) $x = [BitConverter]::GetBytes([int]$v); [Array]::Reverse($x); $m.Write($x, 0, 4) }
$parts = @(@('ic07', 128), @('ic08', 256), @('ic09', 512), @('ic10', 1024)) | ForEach-Object { , @($_[0], (Get-Png $_[1])) }
$tag = { param($s) $m.Write([Text.Encoding]::ASCII.GetBytes($s), 0, 4) }
& $tag 'icns'; & $be (8 + ($parts | ForEach-Object { 8 + $_[1].Length } | Measure-Object -Sum).Sum)
foreach ($x in $parts) { & $tag $x[0]; & $be (8 + $x[1].Length); $m.Write($x[1], 0, $x[1].Length) }
[IO.File]::WriteAllBytes("$Root\cps2recomp\assets\icon\icon.icns", $m.ToArray())
[IO.File]::WriteAllText("$Root\cps2recomp\assets\icon\icon.svg", @'
<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 256 256"><rect width="256" height="256" rx="46" fill="#0e1713"/>
<g fill="#f33340" transform="translate(-48.3 -37.9) scale(4.248 4.673)"><path d="M18 49 34 22h7L25 49zM36 22h6l-5.4 27h-6zM29 38h9l-1 5h-9zM45 22h20l-1.2 6h-20zM45 22h6l-5.4 27h-6zM41 43h19l-1.2 6h-19zM51 33h11l-1 5H50zM56 33h6l-3.2 16h-6z"/></g></svg>
'@.Replace("`r", '') + "`n")
# The picture inside each game's program: its window's icon
$t = New-Object Text.StringBuilder
[void]$t.Append("// SPDX-License-Identifier: GPL-3.0-only`n// The logo of Arcade Games as a PNG (made by scripts/make_icon.ps1: do not edit)`n#pragma once`n#include <cstddef>`n`ninline constexpr unsigned char kIconPng[] = {`n")
for ($i = 0; $i -lt $png.Length; $i += 16) { [void]$t.Append('    ' + (($png[$i..([Math]::Min($i + 15, $png.Length - 1))] | ForEach-Object { '0x{0:x2},' -f $_ }) -join ' ') + "`n") }
[void]$t.Append("};`ninline constexpr size_t kIconPngSize = sizeof(kIconPng);`n")
[IO.File]::WriteAllText("$Root\cps2recomp\assets\icon\icon_png.h", $t.ToString())
"icon written: $($ico.Length) bytes, picture $($png.Length) bytes"
