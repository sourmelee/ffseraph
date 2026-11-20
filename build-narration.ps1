param(
    [switch]$Reconfigure,
    [string]$BuildDir = 'build',
    [string]$OraclePython,
    [string]$OracleFixtures
)

$ErrorActionPreference = 'Stop'
$projectDir = $PSScriptRoot
$buildPath = Join-Path $projectDir $BuildDir
$exePath = Join-Path $buildPath 'Release\ffseraph_narration.exe'

# Same native-process handling used by the repository's build.ps1.
# It normalizes Path/PATH for MSBuild on Windows PowerShell 5.1.
function Invoke-SeraphNative([string]$Program, [string[]]$Arguments) {
    $info = [Diagnostics.ProcessStartInfo]::new()
    $info.FileName = (Get-Command $Program -ErrorAction Stop).Source
    $info.UseShellExecute = $false
    $info.CreateNoWindow = $true
    $info.RedirectStandardOutput = $true
    $info.RedirectStandardError = $true
    $info.WorkingDirectory = $projectDir

    $envCopy = @{}
    foreach ($entry in [Environment]::GetEnvironmentVariables().GetEnumerator()) {
        $envCopy[$entry.Key] = $entry.Value
    }
    $info.Environment.Clear()
    foreach ($key in $envCopy.Keys) {
        $info.Environment[$key] = $envCopy[$key]
    }

    if ($null -ne $info.ArgumentList) {
        foreach ($arg in $Arguments) { [void]$info.ArgumentList.Add($arg) }
    } else {
        # ProcessStartInfo.ArgumentList is unavailable on Windows PowerShell 5.1.
        $info.Arguments = ($Arguments | ForEach-Object {
            if ($_ -match '[\s"]') {
                '"' + ($_ -replace '(\\*)"', '$1$1\"' -replace '(\\+)$', '$1$1') + '"'
            } else { $_ }
        }) -join ' '
    }

    $process = [Diagnostics.Process]::Start($info)
    if ($null -eq $process) { throw "Could not start $Program" }
    $stdout = $process.StandardOutput.ReadToEndAsync()
    $stderr = $process.StandardError.ReadToEndAsync()
    $process.WaitForExit()
    $output = $stdout.GetAwaiter().GetResult()
    $errors = $stderr.GetAwaiter().GetResult()
    if ($output) { Write-Host $output }
    if ($errors) { Write-Host $errors }
    if ($process.ExitCode -ne 0) {
        throw "$Program failed with exit code $($process.ExitCode)"
    }
}

# LNK1104 usually means the existing .exe is locked by a running process.
$running = @(Get-Process -Name 'ffseraph_narration' -ErrorAction SilentlyContinue)
if ($running.Count -gt 0) {
    $ids = ($running | ForEach-Object { $_.Id }) -join ', '
    throw "ffseraph_narration.exe is running (PID: $ids). Close the game and rerun this script."
}

if ($Reconfigure -or -not (Test-Path (Join-Path $buildPath 'CMakeCache.txt'))) {
    Write-Host 'Configuring FFSeraph...' -ForegroundColor Cyan
    $configureArgs = @('-S', $projectDir, '-B', $buildPath, '-G', 'Visual Studio 17 2022', '-A', 'x64')
    if ($OraclePython) { $configureArgs += "-DPython3_EXECUTABLE=$OraclePython" }
    if ($OracleFixtures) { $configureArgs += "-DSERAPH_ORACLE_FIXTURES=$OracleFixtures" }
    Invoke-SeraphNative 'cmake' $configureArgs
}

Write-Host 'Building ONLY ffseraph_narration and its required dependencies...' -ForegroundColor Cyan
try {
    Invoke-SeraphNative 'cmake' @('--build', $buildPath, '--config', 'Release', '--target', 'ffseraph_narration')
} catch {
    Write-Warning 'If the error is LNK1104, make sure ffseraph_narration.exe is closed. Also check antivirus and file permissions.'
    throw
}

if (-not (Test-Path $exePath)) {
    throw "Build command finished, but the expected executable was not found: $exePath"
}
Write-Host "Success: $exePath" -ForegroundColor Green
