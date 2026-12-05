param()

# Genera los recursos del HUD in-game de la pantalla baja:
#   gfx/hud/wall.png  - la pared de ladrillo blanco del colegio
#                       (WallTextures/WhiteBrickWall.png, 128x128), que hace de
#                       fondo en mosaico (antes era la pizarra "wow").
#   gfx/hud.t3s       - spritesheet para tex3ds.

Add-Type -AssemblyName System.Drawing

$portDir = Split-Path -Parent $PSScriptRoot
$root = Split-Path -Parent $portDir
$src = Join-Path $root 'Assets\Texture2D\SchoolHouse\WallTextures\WhiteBrickWall.png'
$outDir = Join-Path $portDir 'gfx\hud'
if (-not (Test-Path $outDir)) { New-Item -ItemType Directory -Path $outDir | Out-Null }
Remove-Item (Join-Path $outDir '*.png') -ErrorAction SilentlyContinue

$img = [System.Drawing.Bitmap]::FromFile($src)
$wall = $img.Clone((New-Object System.Drawing.Rectangle 0, 0, $img.Width, $img.Height),
                   [System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
$img.Dispose()
$wall.Save((Join-Path $outDir 'wall.png'), [System.Drawing.Imaging.ImageFormat]::Png)
$wall.Dispose()

$t3s = "--atlas -f rgba5551 -z none`nhud/wall.png`n"
[IO.File]::WriteAllText((Join-Path $portDir 'gfx\hud.t3s'), $t3s)
Write-Output 'wall.png (128x128) + hud.t3s'
