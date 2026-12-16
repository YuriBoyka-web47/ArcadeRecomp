# Draws Arcade Launcher's icon (a joystick and two buttons, our own drawing: the same picture the launcher's top
# bar shows, gui.cpp draw_logo) and writes it as an .ico with the sizes Windows asks for.
#   powershell -ExecutionPolicy Bypass -File scripts\make_icon.ps1
param([string]$Out = (Join-Path $PSScriptRoot '..\neogeo-launcher\packaging\windows\arcade-launcher.ico'),
      [string]$Png = (Join-Path $PSScriptRoot '..\share_files\arcade-launcher-logo.png'))
Add-Type -AssemblyName System.Drawing

function New-Logo([int]$size) {
    $bmp = New-Object System.Drawing.Bitmap $size, $size, ([System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
    $g = [System.Drawing.Graphics]::FromImage($bmp)
    $g.SmoothingMode = 'AntiAlias'
    $g.PixelOffsetMode = 'HighQuality'
    $g.Clear([System.Drawing.Color]::Transparent)
    $u = $size / 36.0
    function Rounded([single]$x, [single]$y, [single]$w, [single]$h, [single]$r) {
        $p = New-Object System.Drawing.Drawing2D.GraphicsPath
        $d = 2 * $r
        $p.AddArc($x, $y, $d, $d, 180, 90); $p.AddArc($x + $w - $d, $y, $d, $d, 270, 90)
        $p.AddArc($x + $w - $d, $y + $h - $d, $d, $d, 0, 90); $p.AddArc($x, $y + $h - $d, $d, $d, 90, 90)
        $p.CloseFigure(); $p
    }
    $c = { param($r, $gr, $b) New-Object System.Drawing.SolidBrush ([System.Drawing.Color]::FromArgb(255, $r, $gr, $b)) }
    $tile = Rounded (0.75 * $u) (0.75 * $u) (34.5 * $u) (34.5 * $u) (8.5 * $u)
    $g.FillPath((& $c 20 27 42), $tile)
    $pen = New-Object System.Drawing.Pen ([System.Drawing.Color]::FromArgb(255, 124, 196, 255)), ([single]([Math]::Max(1.0, 1.6 * $u)))
    $g.DrawPath($pen, $tile)
    $g.FillPath((& $c 124 196 255), (Rounded (6 * $u) (25 * $u) (24 * $u) (5 * $u) (2.4 * $u)))          # base
    $stick = New-Object System.Drawing.Pen ([System.Drawing.Color]::FromArgb(255, 232, 236, 242)), ([single](3 * $u))
    $g.DrawLine($stick, [single](13 * $u), [single](25.5 * $u), [single](13 * $u), [single](13 * $u))    # stick
    $g.FillEllipse((& $c 240 128 116), [single](8 * $u), [single](5.5 * $u), [single](10 * $u), [single](10 * $u))    # ball
    $g.FillEllipse((& $c 255 200 110), [single](19.4 * $u), [single](18.4 * $u), [single](5.2 * $u), [single](5.2 * $u))   # buttons
    $g.FillEllipse((& $c 126 224 168), [single](24.9 * $u), [single](15.4 * $u), [single](5.2 * $u), [single](5.2 * $u))
    $g.Dispose()
    $bmp
}

$sizes = 16, 24, 32, 48, 64, 256
$images = @()
foreach ($s in $sizes) {
    $bmp = New-Logo $s
    $ms = New-Object System.IO.MemoryStream
    if ($s -ge 256) { $bmp.Save($ms, [System.Drawing.Imaging.ImageFormat]::Png) }
    else {
        # a 32-bit picture as the .ico format keeps it: header, rows from the bottom up (BGRA), then an empty mask
        $bw = New-Object System.IO.BinaryWriter $ms
        $bw.Write([int]40); $bw.Write([int]$s); $bw.Write([int]($s * 2)); $bw.Write([int16]1); $bw.Write([int16]32)
        $bw.Write([int]0); $bw.Write([int]0); $bw.Write([int]0); $bw.Write([int]0); $bw.Write([int]0); $bw.Write([int]0)
        for ($y = $s - 1; $y -ge 0; $y--) {
            for ($x = 0; $x -lt $s; $x++) { $p = $bmp.GetPixel($x, $y); $bw.Write([byte]$p.B); $bw.Write([byte]$p.G); $bw.Write([byte]$p.R); $bw.Write([byte]$p.A) }
        }
        $row = [int]([Math]::Ceiling($s / 32.0) * 4)
        $bw.Write((New-Object byte[] ($row * $s)))
        $bw.Flush()
    }
    $images += , $ms.ToArray()
    if ($s -eq 256) { $bmp.Save($Png, [System.Drawing.Imaging.ImageFormat]::Png) }
    $bmp.Dispose()
}
$fs = [System.IO.File]::Create($Out)
$w = New-Object System.IO.BinaryWriter $fs
$w.Write([int16]0); $w.Write([int16]1); $w.Write([int16]$sizes.Count)
$offset = 6 + 16 * $sizes.Count
for ($i = 0; $i -lt $sizes.Count; $i++) {
    $s = $sizes[$i]
    $w.Write([byte]($s % 256)); $w.Write([byte]($s % 256)); $w.Write([byte]0); $w.Write([byte]0)
    $w.Write([int16]1); $w.Write([int16]32); $w.Write([int]$images[$i].Length); $w.Write([int]$offset)
    $offset += $images[$i].Length
}
foreach ($img in $images) { $w.Write($img) }
$w.Close()
"icon written: $Out ($((Get-Item $Out).Length) bytes); picture: $Png"
