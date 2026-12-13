[CmdletBinding()]
param([string]$Toolchain='')
$ErrorActionPreference='Stop'
$projectRoot=Split-Path -Parent $PSScriptRoot
if(-not $Toolchain){$Toolchain=$env:TIKO_TOOLCHAIN}
if(-not $Toolchain){$Toolchain=(Get-ChildItem -LiteralPath (Join-Path (Split-Path -Parent $projectRoot) '.tools') -Directory -Filter 'llvm-mingw-*'|Sort-Object Name -Descending|Select-Object -First 1).FullName}
$compiler=Join-Path $Toolchain 'bin/x86_64-w64-mingw32-clang++.exe'
if(-not (Test-Path -LiteralPath $compiler)){throw 'Run scripts/bootstrap.ps1 or supply -Toolchain'}
if(-not (Get-Command ffmpeg -ErrorAction SilentlyContinue)){throw 'Install FFmpeg to encode documentation media; the app does not require it.'}
Push-Location $projectRoot
try{
 New-Item -ItemType Directory -Path build/demo-frames,docs/assets -Force|Out-Null
 $sources=@('scripts/render-demo.cpp','src/presentation/drawing.cpp','src/presentation/flip_renderer.cpp','src/domain/model.cpp','src/platform/settings.cpp','third_party/desktop-clock/world_clock.cpp','third_party/desktop-clock/window_pos.cpp')
 & $compiler '-std=c++17' '-O2' '-DUNICODE' '-D_UNICODE' '-DNOMINMAX' '-D_WIN32_WINNT=0x0A00' '-static' '-municode' @sources '-ld2d1' '-ldwrite' '-lole32' '-lgdi32' '-luser32' '-lshell32' '-ladvapi32' '-luuid' '-o' 'build/Tiko.Demo.exe'
 if($LASTEXITCODE -ne 0){throw 'Demo renderer build failed'}
 & build/Tiko.Demo.exe
 if($LASTEXITCODE -ne 0){throw 'Demo rendering failed'}
 & ffmpeg -hide_banner -loglevel error -y -i build/demo-gallery.bmp -frames:v 1 docs/assets/gallery.png
 if($LASTEXITCODE -ne 0){throw 'Gallery encoding failed'}
 & ffmpeg -hide_banner -loglevel error -y -framerate 25 -i build/demo-frames/frame-%03d.bmp -filter_complex '[0:v]split[a][b];[a]palettegen=stats_mode=diff[p];[b][p]paletteuse=dither=bayer:bayer_scale=3' -loop 0 docs/assets/flip.gif
 if($LASTEXITCODE -ne 0){throw 'GIF encoding failed'}
 Get-Item docs/assets/gallery.png,docs/assets/flip.gif|Select-Object Name,Length
}finally{Pop-Location}
