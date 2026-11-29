param()

# Recursos de Baldi para el port:
#   gfx/baldi/slap_0..4.png     - Baldi_Slap0000/06/12/18/24 (Baldi_Slap.anim),
#                                 106x256 sin recortar (el pivot es el centro).
#   gfx/baldi/wave_000..099.png - Baldi_Wave0000..0099 (BaldiWave.anim, tutor)
#                                 a media resolucion (71x128) para caber en un
#                                 atlas de 1024x1024.
#   gfx/gameover/go_0..4.png, go_rare.png - pantallas de GameOver.unity
#                                 (0,1,2,3,5 y la rara 99) a 256x256.
# Los sprites guardan el alfa recortado (alpha test); las pantallas son opacas.

Add-Type -AssemblyName System.Drawing

$portDir = Split-Path -Parent $PSScriptRoot
$root = Split-Path -Parent $portDir
$baldiDir = Join-Path $root 'Assets\Texture2D\CharacterSprites\Baldi'
$goDir = Join-Path $root 'Assets\Texture2D\Screens\GameOver'
$outBaldi = Join-Path $portDir 'gfx\baldi'
$outGo = Join-Path $portDir 'gfx\gameover'
foreach ($d in @($outBaldi, $outGo)) { if (-not (Test-Path $d)) { New-Item -ItemType Directory -Path $d | Out-Null } }

function Save-Scaled([string]$src, [string]$dst, [int]$w, [int]$h, [bool]$cutout) {
    $img = [System.Drawing.Bitmap]::FromFile($src)
    $bmp = New-Object System.Drawing.Bitmap $w, $h, ([System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
    $g = [System.Drawing.Graphics]::FromImage($bmp)
    if ($cutout) { $g.Clear([System.Drawing.Color]::Transparent) } else { $g.Clear([System.Drawing.Color]::Black) }
    $g.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
    $g.PixelOffsetMode = [System.Drawing.Drawing2D.PixelOffsetMode]::HighQuality
    $g.DrawImage($img, 0, 0, $w, $h)
    $g.Dispose(); $img.Dispose()
    if ($cutout) {
        $rect = New-Object System.Drawing.Rectangle 0, 0, $w, $h
        $data = $bmp.LockBits($rect, [System.Drawing.Imaging.ImageLockMode]::ReadWrite, [System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
        $bytes = New-Object byte[] ($data.Stride * $h)
        [System.Runtime.InteropServices.Marshal]::Copy($data.Scan0, $bytes, 0, $bytes.Length)
        for ($i = 0; $i -lt $bytes.Length; $i += 4) {
            if ($bytes[$i + 3] -ge 128) { $bytes[$i + 3] = 255 }
            else { $bytes[$i] = 0; $bytes[$i + 1] = 0; $bytes[$i + 2] = 0; $bytes[$i + 3] = 0 }
        }
        [System.Runtime.InteropServices.Marshal]::Copy($bytes, 0, $data.Scan0, $bytes.Length)
        $bmp.UnlockBits($data)
    }
    $bmp.Save($dst, [System.Drawing.Imaging.ImageFormat]::Png)
    $bmp.Dispose()
}

# --- Bofetada (Baldi enfadado) ---------------------------------------------
$slapFrames = @('0000', '0006', '0012', '0018', '0024')
$t3s = "--atlas -f rgba5551 -z none`n"
for ($i = 0; $i -lt $slapFrames.Count; $i++) {
    Save-Scaled (Join-Path $baldiDir "Angry\Baldi_Slap$($slapFrames[$i]).png") (Join-Path $outBaldi "slap_$i.png") 106 256 $true
    $t3s += "baldi/slap_$i.png`n"
}
[IO.File]::WriteAllText((Join-Path $portDir 'gfx\baldi.t3s'), $t3s)

# --- Saludo del tutor ----------------------------------------------------------
$t3s = "--atlas -f rgba5551 -z none`n"
for ($i = 0; $i -lt 100; $i++) {
    $n = '{0:D4}' -f $i
    $name = 'wave_{0:D3}.png' -f $i
    Save-Scaled (Join-Path $baldiDir "Baldi_Wave$n.png") (Join-Path $outBaldi $name) 71 128 $true
    $t3s += "baldi/$name`n"
}
[IO.File]::WriteAllText((Join-Path $portDir 'gfx\baldi_wave.t3s'), $t3s)

# --- Game over ------------------------------------------------------------------
$goFiles = @('0', '1', '2', '3', '5', '99')
$t3s = "--atlas -f rgba5551 -z none`n"
for ($i = 0; $i -lt $goFiles.Count; $i++) {
    $name = if ($i -lt 5) { "go_$i.png" } else { 'go_rare.png' }
    Save-Scaled (Join-Path $goDir "$($goFiles[$i]).png") (Join-Path $outGo $name) 256 256 $false
    $t3s += "gameover/$name`n"
}
[IO.File]::WriteAllText((Join-Path $portDir 'gfx\gameover.t3s'), $t3s)
Write-Output 'baldi.t3s (5), baldi_wave.t3s (100), gameover.t3s (6)'
