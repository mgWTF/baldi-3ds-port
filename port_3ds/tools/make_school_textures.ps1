param([string]$Manifest = 'school_textures.tsv')
# -Manifest billboard_textures.tsv genera tambien los sprites decorativos.

# Genera los PNGs que consume gfx/school.t3s a partir del manifiesto
# escrito por tools/export_geometry.py. Todas las texturas se aplanan sobre
# blanco (materiales opacos: su alfa se ignora); las marcadas 'cutout' en
# el manifiesto (Window) conservan el alfa recortado para el alpha test y se reducen como maximo a 128px,
# que es el maxTextureSize que tenian en Unity.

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
$manifest = Join-Path $PSScriptRoot $Manifest
$outDir = Join-Path $portDir 'gfx\school_tex'
if (-not (Test-Path $outDir)) { New-Item -ItemType Directory -Path $outDir | Out-Null }

$lines = [IO.File]::ReadAllLines($manifest)
foreach ($line in $lines) {
    if ([string]::IsNullOrWhiteSpace($line)) { continue }
    $parts = $line -split "`t"
    $source = $parts[1]
    $outName = $parts[2]
    $outPath = Join-Path $outDir $outName
    $cutout = ($parts.Count -gt 3 -and $parts[3] -eq 'cutout')

    if ($source -eq '__FLAT_WHITE__') {
        $bmp = New-Object System.Drawing.Bitmap 4, 4
        $gfx = [System.Drawing.Graphics]::FromImage($bmp)
        $gfx.Clear([System.Drawing.Color]::White)
        $gfx.Dispose()
        $bmp.Save($outPath, [System.Drawing.Imaging.ImageFormat]::Png)
        $bmp.Dispose()
        Write-Output "flat -> $outName"
        continue
    }

    $srcPath = Join-Path $root ($source -replace '/', '\')
    if (-not (Test-Path $srcPath)) { throw "No existe: $srcPath" }

    $src = [System.Drawing.Bitmap]::FromFile($srcPath)
    # 'raw': material opaco con una textura con alfa (Unity ignora el alfa y
    # pinta el RGB guardado debajo, p.ej. la puerta abierta de Secret.unity).
    # Se pone el alfa a 255 conservando ese RGB antes de reducirla.
    if ($parts.Count -gt 3 -and $parts[3] -eq 'raw') {
        $opaque = New-Object System.Drawing.Bitmap $src.Width, $src.Height, ([System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
        for ($yy = 0; $yy -lt $src.Height; $yy++) {
            for ($xx = 0; $xx -lt $src.Width; $xx++) {
                $c = $src.GetPixel($xx, $yy)
                $opaque.SetPixel($xx, $yy, [System.Drawing.Color]::FromArgb(255, $c.R, $c.G, $c.B))
            }
        }
        $src.Dispose()
        $src = $opaque
    }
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
    # Con el modo de borde por defecto GDI mezcla el borde con el fondo y deja
    # un marco claro (se veia alrededor de la foto falsa de Secret.unity).
    # TileFlipXY repite el propio borde de la imagen, como el original.
    $attr = New-Object System.Drawing.Imaging.ImageAttributes
    $attr.SetWrapMode([System.Drawing.Drawing2D.WrapMode]::TileFlipXY)
    $gfx.DrawImage($src, [System.Drawing.Rectangle]::new(0, 0, $w, $h), 0, 0, $src.Width, $src.Height, [System.Drawing.GraphicsUnit]::Pixel, $attr)
    $attr.Dispose()
    $gfx.Dispose()
    $src.Dispose()
    if ($cutout) { Convert-ToCutout $bmp }

    $bmp.Save($outPath, [System.Drawing.Imaging.ImageFormat]::Png)
    $bmp.Dispose()
    Write-Output "$($srcPath | Split-Path -Leaf) -> $outName ($w x $h)"
}
