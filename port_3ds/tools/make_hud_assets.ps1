param()

# Genera los recursos del HUD in-game de la pantalla baja:
#   gfx/hud/board.png  - pizarra "wow" (WallTextures/Chalkboards/wow.png)
#                        recortada a 240x180 (4:3) alrededor del marco de
#                        madera (x 16..239, y 32..175 en el PNG de 256x256),
#                        para escalarla a 320x240 sin deformarla.
#   gfx/hud.t3s        - spritesheet para tex3ds.

Add-Type -AssemblyName System.Drawing

$portDir = Split-Path -Parent $PSScriptRoot
$root = Split-Path -Parent $portDir
$src = Join-Path $root 'Assets\Texture2D\SchoolHouse\WallTextures\Chalkboards\wow.png'
$outDir = Join-Path $portDir 'gfx\hud'
if (-not (Test-Path $outDir)) { New-Item -ItemType Directory -Path $outDir | Out-Null }

$img = [System.Drawing.Bitmap]::FromFile($src)
$crop = New-Object System.Drawing.Rectangle 8, 14, 240, 180
$board = $img.Clone($crop, [System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
$img.Dispose()
$board.Save((Join-Path $outDir 'board.png'), [System.Drawing.Imaging.ImageFormat]::Png)
$board.Dispose()

$t3s = "--atlas -f rgba5551 -z none`nhud/board.png`n"
[IO.File]::WriteAllText((Join-Path $portDir 'gfx\hud.t3s'), $t3s)
Write-Output 'board.png (240x180) + hud.t3s'
