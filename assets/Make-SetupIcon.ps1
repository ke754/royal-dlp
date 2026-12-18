param([Parameter(Mandatory = $true)][string]$Source)
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing
$image = [Drawing.Image]::FromFile((Resolve-Path -LiteralPath $Source).Path)
try {
    $master = New-Object Drawing.Bitmap 1024, 1024
    $g = [Drawing.Graphics]::FromImage($master)
    try {
        $g.SmoothingMode = [Drawing.Drawing2D.SmoothingMode]::AntiAlias
        $g.InterpolationMode = [Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
        $g.PixelOffsetMode = [Drawing.Drawing2D.PixelOffsetMode]::HighQuality
        $side = [int]([Math]::Min($image.Width, $image.Height) * 0.92)
        $src = New-Object Drawing.Rectangle ([int](($image.Width-$side)/2)), ([int](($image.Height-$side)/2)), $side, $side
        $clip = New-Object Drawing.Drawing2D.GraphicsPath
        $radius = 220
        $clip.AddArc(0, 0, $radius, $radius, 180, 90)
        $clip.AddArc(1024-$radius, 0, $radius, $radius, 270, 90)
        $clip.AddArc(1024-$radius, 1024-$radius, $radius, $radius, 0, 90)
        $clip.AddArc(0, 1024-$radius, $radius, $radius, 90, 90)
        $clip.CloseFigure()
        $g.SetClip($clip)
        $g.DrawImage($image, (New-Object Drawing.Rectangle 0, 0, 1024, 1024), $src, [Drawing.GraphicsUnit]::Pixel)
        $clip.Dispose()
    } finally { $g.Dispose() }
    $master.Save((Join-Path $PSScriptRoot 'royal-setup.png'), [Drawing.Imaging.ImageFormat]::Png)
    $sizes = @(16, 24, 32, 48, 64, 128, 256)
    $frames = @()
    foreach ($size in $sizes) {
        $bmp = New-Object Drawing.Bitmap $size, $size
        $graphics = [Drawing.Graphics]::FromImage($bmp)
        $stream = New-Object IO.MemoryStream
        try {
            $graphics.InterpolationMode = [Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
            $graphics.DrawImage($master, 0, 0, $size, $size)
            $bmp.Save($stream, [Drawing.Imaging.ImageFormat]::Png)
            $frames += ,$stream.ToArray()
        } finally { $stream.Dispose(); $graphics.Dispose(); $bmp.Dispose() }
    }
    $writer = New-Object IO.BinaryWriter ([IO.File]::Create((Join-Path $PSScriptRoot 'royal-setup.ico')))
    try {
        $writer.Write([uint16]0)
        $writer.Write([uint16]1)
        $writer.Write([uint16]$sizes.Count)
        $offset = 6 + 16 * $sizes.Count
        for ($i = 0; $i -lt $sizes.Count; $i++) {
            $dimension = if ($sizes[$i] -eq 256) { 0 } else { $sizes[$i] }
            $writer.Write([byte]$dimension)
            $writer.Write([byte]$dimension)
            $writer.Write([byte]0)
            $writer.Write([byte]0)
            $writer.Write([uint16]1)
            $writer.Write([uint16]32)
            $writer.Write([uint32]$frames[$i].Length)
            $writer.Write([uint32]$offset)
            $offset += $frames[$i].Length
        }
        foreach ($frame in $frames) { $writer.Write([byte[]]$frame) }
    } finally { $writer.Dispose() }
    $master.Dispose()
} finally { $image.Dispose() }
