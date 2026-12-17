<#
.SYNOPSIS
Build the Windows player game: the SDL frontend (ffseraph_desktop.exe), the
same game as Linux, Android and macOS (owner decision, 16 December 2026).
Downloads the pinned SDL2 and SDL2_ttf Visual C++ development packages once
(checked by SHA-256) into build/third_party. The GDI+ build
(build-narration.ps1) stays the developer and research tool.
.EXAMPLE
.\build-game.ps1
#>
[CmdletBinding()]
param(
    [string]$BuildDir = 'build/sdl',
    [switch]$Reconfigure
)

$ErrorActionPreference = 'Stop'
$projectDir = $PSScriptRoot
$buildPath = Join-Path $projectDir $BuildDir
$thirdParty = Join-Path $projectDir 'build/third_party'
$packages = @(
    @{ Name = 'SDL2-2.30.11'; Url = 'https://github.com/libsdl-org/SDL/releases/download/release-2.30.11/SDL2-devel-2.30.11-VC.zip';
       Sha256 = '6e524b5f0e3ecd9fe3b439336b5e7c3fe597e8823e8e62c8e3074d335e9ca7d9' },
    @{ Name = 'SDL2_ttf-2.24.0'; Url = 'https://github.com/libsdl-org/SDL_ttf/releases/download/release-2.24.0/SDL2_ttf-devel-2.24.0-VC.zip';
       Sha256 = '2dea8ea01e04756ead27e196a681034ed71342562a75b512ea279fcdfde83307' }
)
New-Item -ItemType Directory -Path $thirdParty -Force | Out-Null
$prefixes = @()
foreach ($package in $packages) {
    $folder = Join-Path $thirdParty $package.Name
    if (-not (Test-Path -LiteralPath (Join-Path $folder 'cmake') -PathType Container)) {
        $zip = Join-Path $thirdParty ($package.Name + '-VC.zip')
        if (-not (Test-Path -LiteralPath $zip)) {
            Write-Host "Downloading $($package.Name)..." -ForegroundColor Cyan
            Invoke-WebRequest -Uri $package.Url -OutFile $zip -UseBasicParsing
        }
        $hash = (Get-FileHash -Algorithm SHA256 -LiteralPath $zip).Hash.ToLowerInvariant()
        if ($hash -ne $package.Sha256) {
            Remove-Item -LiteralPath $zip -Force
            throw "$($package.Name): SHA-256 mismatch ($hash). The download was removed; run again."
        }
        Expand-Archive -LiteralPath $zip -DestinationPath $thirdParty -Force
    }
    $prefixes += $folder
}

$running = @(Get-Process -Name 'ffseraph_desktop' -ErrorAction SilentlyContinue)
if ($running.Count -gt 0) { throw 'ffseraph_desktop.exe is running. Close it and run again.' }

if ($Reconfigure -or -not (Test-Path (Join-Path $buildPath 'CMakeCache.txt'))) {
    Write-Host 'Configuring the SDL game...' -ForegroundColor Cyan
    & cmake -S $projectDir -B $buildPath -G 'Visual Studio 17 2022' -A x64 -DSERAPH_SDL_FRONTEND=ON `
        -DSERAPH_ORACLE_TESTS=OFF "-DCMAKE_PREFIX_PATH=$($prefixes -join ';')"
    if ($LASTEXITCODE -ne 0) { throw 'CMake configure failed.' }
}
& cmake --build $buildPath --config Release --target ffseraph_desktop
if ($LASTEXITCODE -ne 0) { throw 'Building ffseraph_desktop failed.' }
$exe = Join-Path $buildPath 'Release/ffseraph_desktop.exe'
if (-not (Test-Path -LiteralPath $exe)) { throw "Expected $exe" }
Write-Host "Success: $exe" -ForegroundColor Green
