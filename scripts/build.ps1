[CmdletBinding()]
param(
    [ValidateSet('x64','x86','arm64','all')][string]$Architecture='x64',
    [string]$Toolchain='',
    [switch]$Test,
    [switch]$Package,
    [switch]$DebugBuild
)
$ErrorActionPreference='Stop'
$projectRoot = Split-Path -Parent $PSScriptRoot
if (-not $Toolchain) { $Toolchain = $env:TIKO_TOOLCHAIN }
if (-not $Toolchain) {
    $candidates = @(Get-ChildItem -LiteralPath (Join-Path (Split-Path -Parent $projectRoot) '.tools') -Directory -Filter 'llvm-mingw-*' -ErrorAction SilentlyContinue | Sort-Object Name -Descending)
    if ($candidates.Count) { $Toolchain = $candidates[0].FullName }
}
if (-not (Test-Path -LiteralPath (Join-Path $Toolchain 'bin\clang++.exe'))) { throw 'Set -Toolchain or TIKO_TOOLCHAIN to an extracted llvm-mingw UCRT toolchain.' }
$targets = if ($Architecture -eq 'all') { @('x64','x86','arm64') } else { @($Architecture) }
$triples = @{x64='x86_64-w64-mingw32';x86='i686-w64-mingw32';arm64='aarch64-w64-mingw32'}
$sources = @(
    'src\main.cpp','src\application.cpp','src\domain\model.cpp','src\platform\settings.cpp',
    'src\presentation\drawing.cpp','src\presentation\flip_renderer.cpp','src\presentation\widget_window.cpp','src\presentation\manager_window.cpp',
    'src\presentation\manager_render.cpp','src\presentation\manager_editor.cpp',
    'third_party\desktop-clock\world_clock.cpp','third_party\desktop-clock\world_format.cpp','third_party\desktop-clock\window_pos.cpp'
) | ForEach-Object { Join-Path $projectRoot $_ }
foreach ($target in $targets) {
    $output = Join-Path $projectRoot ('build\' + $target)
    New-Item -ItemType Directory -Path $output -Force | Out-Null
    $destinationExe=Join-Path $output 'Tiko.exe'
    if(Get-Process -Name Tiko -ErrorAction SilentlyContinue | Where-Object {$_.Path -eq $destinationExe}){throw "Close $destinationExe before building; Windows locks running executables."}
    $compiler = Join-Path $Toolchain ('bin\' + $triples[$target] + '-clang++.exe')
    $windres = Join-Path $Toolchain ('bin\' + $triples[$target] + '-windres.exe')
    $resource = Join-Path $output 'app.res.o'
    Push-Location (Join-Path $projectRoot 'resources')
    try { & $windres 'app.rc' '-O' 'coff' '-o' $resource; if ($LASTEXITCODE -ne 0) { throw "Resource compilation failed: $target" } }
    finally { Pop-Location }
    $flags = @('-std=c++17','-DUNICODE','-D_UNICODE','-DNOMINMAX','-DWINVER=0x0A00','-D_WIN32_WINNT=0x0A00','-Wall','-Wextra','-Wpedantic','-Wno-missing-field-initializers','-static','-municode')
    if ($DebugBuild) { $flags += @('-O0','-g') } else { $flags += @('-O2','-DNDEBUG','-Wl,--strip-all') }
    $libraries = @('-ld2d1','-ldwrite','-ldwmapi','-luxtheme','-lcomctl32','-lcomdlg32','-luser32','-lgdi32','-lshell32','-lole32','-ladvapi32','-lwinmm','-luuid')
    Write-Host "Building Tiko $target..."
    & $compiler @flags '-mwindows' @sources $resource @libraries '-o' (Join-Path $output 'Tiko.exe')
    if ($LASTEXITCODE -ne 0) { throw "Build failed: $target" }
    if ($Test) {
        $testSources = @('tests\tests.cpp','src\domain\model.cpp','src\platform\settings.cpp','third_party\desktop-clock\world_clock.cpp','third_party\desktop-clock\world_format.cpp','third_party\desktop-clock\window_pos.cpp') | ForEach-Object { Join-Path $projectRoot $_ }
        & $compiler @flags @testSources @libraries '-o' (Join-Path $output 'Tiko.Tests.exe')
        if ($LASTEXITCODE -ne 0) { throw "Test build failed: $target" }
        $nativeArm = $env:PROCESSOR_ARCHITECTURE -eq 'ARM64'
        if ($target -ne 'arm64' -or $nativeArm) { & (Join-Path $output 'Tiko.Tests.exe'); if ($LASTEXITCODE -ne 0) { throw "Tests failed: $target" } }
        else { Write-Host 'ARM64 tests cross-compiled. Run on an ARM64 Windows machine.' }
        $renderSources = @('tests\render_tests.cpp','src\presentation\drawing.cpp','src\presentation\flip_renderer.cpp','src\domain\model.cpp','src\platform\settings.cpp','third_party\desktop-clock\world_clock.cpp','third_party\desktop-clock\window_pos.cpp') | ForEach-Object { Join-Path $projectRoot $_ }
        & $compiler @flags @renderSources @libraries '-o' (Join-Path $output 'Tiko.RenderTests.exe')
        if($LASTEXITCODE -ne 0){throw "Render test build failed: $target"}
        if($target -ne 'arm64' -or $nativeArm){& (Join-Path $output 'Tiko.RenderTests.exe');if($LASTEXITCODE -ne 0){throw "Render tests failed: $target"}}
    }
    if ($Package) {
        $bundle=Join-Path $projectRoot ('dist\tiko-0.1.0-windows-'+$target)
        New-Item -ItemType Directory -Path $bundle,(Join-Path $bundle 'licenses') -Force | Out-Null
        Copy-Item -LiteralPath (Join-Path $output 'Tiko.exe') -Destination $bundle
        foreach ($name in @('README.md','README.vi.md','LICENSE','THIRD_PARTY_NOTICES.md')) { Copy-Item -LiteralPath (Join-Path $projectRoot $name) -Destination $bundle }
        Copy-Item -LiteralPath (Join-Path $projectRoot 'third_party\desktop-clock\LICENSE') -Destination (Join-Path $bundle 'licenses\desktop-clock.txt')
        # Include notices for statically linked llvm-mingw runtime libraries.
        Get-ChildItem -LiteralPath $Toolchain -Filter '*LICENSE*' -File | ForEach-Object { Copy-Item -LiteralPath $_.FullName -Destination (Join-Path $bundle ('licenses\'+$_.Name)) }
        $mingwNotices=Join-Path $Toolchain ($triples[$target]+'\share\mingw32')
        Get-ChildItem -LiteralPath $mingwNotices -Filter 'COPYING*' -File | ForEach-Object {Copy-Item -LiteralPath $_.FullName -Destination (Join-Path $bundle ('licenses\'+$_.Name))}
        Copy-Item -LiteralPath (Join-Path $projectRoot 'docs') -Destination $bundle -Recurse -Force
        $zip=$bundle+'.zip'; Compress-Archive -LiteralPath $bundle -DestinationPath $zip -Force
        (Get-FileHash -LiteralPath $zip -Algorithm SHA256).Hash.ToLower() + '  ' + (Split-Path -Leaf $zip) | Set-Content -LiteralPath ($zip+'.sha256') -Encoding ascii
    }
    Get-Item -LiteralPath (Join-Path $output 'Tiko.exe') | Select-Object FullName,Length
}
