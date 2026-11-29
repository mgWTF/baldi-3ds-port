param()

# Genera los PNGs que consume gfx/doors.t3s a partir de door_textures.tsv.
# 128px max. Todas conservan el alfa recortado (cutout): las puertas abiertas y
# amarillas son Standard Cutout en Unity y las cerradas ya son 100% opacas.

Add-Type -AssemblyName System.Drawing

# Cutout (_Cutoff 0.5 en Unity): se conserva el alfa como 0/255 y los
# pixeles transparentes quedan con RGB=0 (RGBA5551 solo tiene 1 bit de alfa).
function Convert-ToCutout([System.Drawing.Bitmap]$bmp) {
    for ($y = 0; $y -lt $bmp.Height; $y++) {
        for ($x = 0; $x -lt $bmp.Width; $x++) {
            $c = $bmp.GetPixel($x, $y)
            if ($c.A -ge 128) {
                $bmp.SetPixel($x, $y, [System.Drawing.Color]::FromArgb(255, $c.R, $c.G, $c.B))
            } else {
                $bmp.SetPixel($x, $y, [System.Drawing.Color]::FromArgb(0, 0, 0, 0))
            }
        }
    }
}

$portDir = Split-Path -Parent $PSScriptRoot
$root = Split-Path -Parent $portDir
$manifest = Join-Path $PSScriptRoot 'door_textures.tsv'
$outDir = Join-Path $portDir 'gfx\school_tex'
if (-not (Test-Path $outDir)) { New-Item -ItemType Directory -Path $outDir | Out-Null }

$lines = [IO.File]::ReadAllLines($manifest)
foreach ($line in $lines) {
    if ([string]::IsNullOrWhiteSpace($line)) { continue }
    $parts = $line -split "`t"
    $source = $parts[1]
    $outName = $parts[2]
    $outPath = Join-Path $outDir $outName
    $cutout = $true

    if ($source -eq '__FLAT_WHITE__') {
        $bmp = New-Object System.Drawing.Bitmap 4, 4
        $gfx = [System.Drawing.Graphics]::FromImage($bmp)
        $gfx.Clear([System.Drawing.Color]::White)
        $gfx.Dispose()
        $bmp.Save($outPath, [System.Drawing.Imaging.ImageFormat]::Png)
        $bmp.Dispose()
        continue
    }

    $srcPath = Join-Path $root ($source -replace '/', '\')
    if (-not (Test-Path $srcPath)) { throw "No existe: $srcPath" }
    $src = [System.Drawing.Bitmap]::FromFile($srcPath)
    $factor = [Math]::Min(1.0, 128.0 / [Math]::Max($src.Width, $src.Height))
    $w = [Math]::Max(1, [int][Math]::Round($src.Width * $factor))
    $h = [Math]::Max(1, [int][Math]::Round($src.Height * $factor))

    $bmp = New-Object System.Drawing.Bitmap $w, $h
    $gfx = [System.Drawing.Graphics]::FromImage($bmp)
    if ($cutout) { $gfx.Clear([System.Drawing.Color]::Transparent) }
    else { $gfx.Clear([System.Drawing.Color]::White) }
    $gfx.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
    $gfx.PixelOffsetMode = [System.Drawing.Drawing2D.PixelOffsetMode]::HighQuality
    $gfx.CompositingQuality = [System.Drawing.Drawing2D.CompositingQuality]::HighQuality
    $gfx.DrawImage($src, 0, 0, $w, $h)
    $gfx.Dispose()
    $src.Dispose()
    if ($cutout) { Convert-ToCutout $bmp }

    $bmp.Save($outPath, [System.Drawing.Imaging.ImageFormat]::Png)
    $bmp.Dispose()
}
