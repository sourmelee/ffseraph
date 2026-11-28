param(
    [Parameter(Mandatory=$true)][string]$Python,
    [string]$OracleRoot = (Join-Path $PSScriptRoot '../Python'),
    [string]$Output = (Join-Path $PSScriptRoot 'build/portable-launcher')
)

$ErrorActionPreference = 'Stop'
$repo = $PSScriptRoot
$recipeSource = Join-Path $repo 'launcher/recipe-source.json'
$pin = (Get-Content -Raw -LiteralPath $recipeSource | ConvertFrom-Json).commit
$game = Join-Path $repo 'build/Release/ffseraph_narration.exe'
if (-not (Test-Path -LiteralPath $game -PathType Leaf)) {
    throw 'Build ffseraph_narration in Release before packaging.'
}

$work = Join-Path $repo ('build/launcher-package-' + [guid]::NewGuid().ToString('N'))
$oracle = Join-Path $work 'oracle'
$archive = Join-Path $work 'oracle.zip'
New-Item -ItemType Directory -Path $work,$Output -Force | Out-Null
& git -C $OracleRoot archive --format=zip --output=$archive $pin ffd data
if ($LASTEXITCODE -ne 0) { throw "FFOracle commit $pin is required." }
Expand-Archive -LiteralPath $archive -DestinationPath $oracle
Push-Location -LiteralPath $repo
try {
    $shared = @('--noconfirm', '--onefile', '--distpath', $Output,
                '--workpath', (Join-Path $work 'build'), '--specpath', $work)
    & $Python -m PyInstaller @shared --windowed --name FFSeraphLauncher 'launcher/ffseraph_launcher.py'
    if ($LASTEXITCODE -ne 0) { throw 'FFSeraphLauncher packaging failed.' }
    $converter = @('--console', '--name', 'FFOracleConverter', '--paths', $oracle, '--collect-all', 'PIL',
                   '--add-data', "${recipeSource}:.",
                   '--add-data', "$(Join-Path $oracle 'data'):data",
                   '--add-data', "$(Join-Path $oracle 'ffd/sprites/mappings'):ffd/sprites/mappings",
                   'launcher/asset_converter.py')
    & $Python -m PyInstaller @shared @converter
    if ($LASTEXITCODE -ne 0) { throw 'FFOracleConverter packaging failed.' }
    Copy-Item -LiteralPath $game -Destination (Join-Path $Output 'FFSeraphGame.exe')
} finally {
    Pop-Location
}
Write-Host "Portable launcher built in $Output"
