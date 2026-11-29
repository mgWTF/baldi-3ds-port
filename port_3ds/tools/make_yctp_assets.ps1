# Prepara los recursos del "You Can Think Pad" para citro2d.
# Fuentes: Assets/Texture2D/YCTPTextures y Assets/Font/COMIC.ttf (decompile 1.4.3).
Add-Type -AssemblyName System.Drawing

$root    = (Get-Location).Path
$srcYctp = Join-Path $root 'Assets\Texture2D\YCTPTextures'
$padSrc  = Join-Path $srcYctp 'NumberPad'
$fontPath= Join-Path $root 'Assets\Font\COMIC.ttf'
$out     = Join-Path $root 'port_3ds\gfx\yctp'
$gfx     = Join-Path $root 'port_3ds\gfx'

New-Item -ItemType Directory -Force -Path $out | Out-Null
Remove-Item (Join-Path $out '*.png') -ErrorAction SilentlyContinue

# --- Imagenes originales ---
Copy-Item (Join-Path $srcYctp 'YCTP2_NoButtons.png') (Join-Path $out 'yctp.png') -Force
Copy-Item (Join-Path $srcYctp 'Check.png')           (Join-Path $out 'check.png') -Force
Copy-Item (Join-Path $srcYctp 'X.png')               (Join-Path $out 'x.png') -Force
Copy-Item (Join-Path $srcYctp 'Baldi\Frown\Bald_Frown0000.png') (Join-Path $out 'baldi_frown.png') -Force

for ($i = 0; $i -le 9; $i++) {
    Copy-Item (Join-Path $padSrc "$i.png") (Join-Path $out "key_$i.png") -Force
}
Copy-Item (Join-Path $padSrc '-.png')  (Join-Path $out 'key_minus.png') -Force
Copy-Item (Join-Path $padSrc 'C.png')  (Join-Path $out 'key_c.png') -Force
Copy-Item (Join-Path $padSrc 'OK.png') (Join-Path $out 'key_ok.png') -Force

# --- Glifos COMIC.ttf con alfa binario (evita bordes raros en rgba5551) ---
$collection = New-Object System.Drawing.Text.PrivateFontCollection
$collection.AddFontFile($fontPath)
$font = New-Object System.Drawing.Font($collection.Families[0], 20,
        [System.Drawing.FontStyle]::Bold, [System.Drawing.GraphicsUnit]::Pixel)
# Texto negro: en el YCTP original los textos van sobre el panel blanco.
$brush = New-Object System.Drawing.SolidBrush([System.Drawing.Color]::Black)
$format = New-Object System.Drawing.StringFormat
$format.Alignment = [System.Drawing.StringAlignment]::Center
$format.LineAlignment = [System.Drawing.StringAlignment]::Center

$cell = 24
$uiLines = @('--atlas -f rgba5551 -z none')
for ($code = 32; $code -le 126; $code++) {
    $bmp = New-Object System.Drawing.Bitmap($cell, $cell)
    $gfxCtx = [System.Drawing.Graphics]::FromImage($bmp)
    $gfxCtx.Clear([System.Drawing.Color]::Transparent)
    $gfxCtx.TextRenderingHint = [System.Drawing.Text.TextRenderingHint]::AntiAliasGridFit
    $gfxCtx.DrawString([string][char]$code, $font, $brush,
        (New-Object System.Drawing.RectangleF(0, 0, $cell, $cell)), $format)
    $gfxCtx.Dispose()

    # Binzariza el canal alfa: RGB blanco donde hay tinta, transparente fuera.
    for ($y = 0; $y -lt $cell; $y++) {
        for ($x = 0; $x -lt $cell; $x++) {
            $p = $bmp.GetPixel($x, $y)
            if ($p.A -ge 128) { $bmp.SetPixel($x, $y, [System.Drawing.Color]::FromArgb(255,0,0,0)) }
            else              { $bmp.SetPixel($x, $y, [System.Drawing.Color]::Transparent) }
        }
    }
    $name = ('glyph_{0:D3}.png' -f $code)
    $bmp.Save((Join-Path $out $name), [System.Drawing.Imaging.ImageFormat]::Png)
    $bmp.Dispose()
    $uiLines += ('yctp/' + $name)
}
$brush.Dispose(); $font.Dispose(); $collection.Dispose()

# --- Recetas tex3ds ---
# El fondo va aparte: 1024x768 no cabe junto al resto en un Atlas de 1024^2.
[System.IO.File]::WriteAllLines((Join-Path $gfx 'yctp_bg.t3s'),
    @('-f rgba5551 -z none', 'yctp/yctp.png'), (New-Object System.Text.UTF8Encoding($false)))

# Orden fijo de indices en yctp_ui.t3x (ver hud.cpp):
# 0..94   = ASCII 32..126
# 95..104 = teclas 0..9
# 105     = '-', 106 = 'C', 107 = 'OK'
# 108     = Check, 109 = X, 110 = Baldi frown
$extra = @('yctp/key_0.png','yctp/key_1.png','yctp/key_2.png','yctp/key_3.png','yctp/key_4.png',
           'yctp/key_5.png','yctp/key_6.png','yctp/key_7.png','yctp/key_8.png','yctp/key_9.png',
           'yctp/key_minus.png','yctp/key_c.png','yctp/key_ok.png',
           'yctp/check.png','yctp/x.png','yctp/baldi_frown.png')
[System.IO.File]::WriteAllLines((Join-Path $gfx 'yctp_ui.t3s'),
    ($uiLines + $extra), (New-Object System.Text.UTF8Encoding($false)))

Write-Host "Recursos YCTP generados en $out"
Write-Host "Recetas: yctp_bg.t3s, yctp_ui.t3s"
