[CmdletBinding()]
param([string]$Destination='')
$ErrorActionPreference='Stop'
if(-not $Destination){$Destination=Join-Path (Split-Path -Parent (Split-Path -Parent $PSScriptRoot)) '.tools'}
$version='20261202'
$name="llvm-mingw-$version-ucrt-x86_64"
$expected='89853ceeae5863c9e69b13576d0da910b586aff5b250a3a4c2951cd71b497158'
$compiler=Join-Path $Destination ($name+'\bin\clang++.exe')
if(Test-Path -LiteralPath $compiler){Write-Output (Join-Path $Destination $name);exit 0}
New-Item -ItemType Directory -Path $Destination -Force | Out-Null
$archive=Join-Path $Destination ($name+'.zip')
$url="https://github.com/mstorsjo/llvm-mingw/releases/download/$version/$name.zip"
Write-Host 'Downloading the pinned portable compiler (approximately 182 MiB)...'
& curl.exe -L --fail --silent --show-error --retry 2 $url -o $archive
if($LASTEXITCODE -ne 0){throw 'Compiler download failed.'}
if((Get-FileHash -LiteralPath $archive -Algorithm SHA256).Hash.ToLower() -ne $expected){throw 'Compiler archive checksum mismatch. Extraction cancelled.'}
& tar.exe -xf $archive -C $Destination
if($LASTEXITCODE -ne 0){throw 'Compiler extraction failed.'}
Write-Output (Join-Path $Destination $name)
