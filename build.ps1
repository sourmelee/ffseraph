param([switch]$Retail, [string]$OraclePython, [string]$OracleFixtures)
$ErrorActionPreference = 'Stop'
# MSBuild's .NET Framework host rejects simultaneous Path/PATH environment keys.
# Normalize only the child process environment; do not alter user/system settings.
function Invoke-SeraphNative([string]$Program, [string[]]$Arguments) {
    $seraphInfo = [Diagnostics.ProcessStartInfo]::new()
    $seraphInfo.FileName = (Get-Command $Program -ErrorAction Stop).Source
    $seraphInfo.UseShellExecute = $false
    $seraphInfo.CreateNoWindow = $true
    $seraphInfo.RedirectStandardOutput = $true
    $seraphInfo.RedirectStandardError = $true
    $seraphInfo.WorkingDirectory = $PSScriptRoot
    $seraphEnv = @{}
    foreach ($seraphEntry in [Environment]::GetEnvironmentVariables().GetEnumerator()) {
        $seraphEnv[$seraphEntry.Key] = $seraphEntry.Value
    }
    $seraphInfo.Environment.Clear()
    foreach ($seraphKey in $seraphEnv.Keys) { $seraphInfo.Environment[$seraphKey] = $seraphEnv[$seraphKey] }
    if ($null -ne $seraphInfo.ArgumentList) {
        foreach ($seraphArgument in $Arguments) { $seraphInfo.ArgumentList.Add($seraphArgument) }
    } else {
        # Windows PowerShell 5.1 (.NET Framework) has no ArgumentList: quote each argument.
        $seraphInfo.Arguments = ($Arguments | ForEach-Object {
            if ($_ -match '[\s"]') { '"' + ($_ -replace '(\\*)"', '$1$1\"' -replace '(\\+)$', '$1$1') + '"' } else { $_ }
        }) -join ' '
    }
    $seraphProcess = [Diagnostics.Process]::Start($seraphInfo)
    $seraphOut = $seraphProcess.StandardOutput.ReadToEndAsync()
    $seraphErr = $seraphProcess.StandardError.ReadToEndAsync()
    $seraphProcess.WaitForExit()
    Write-Output $seraphOut.GetAwaiter().GetResult()
    $seraphErrors = $seraphErr.GetAwaiter().GetResult()
    if ($seraphErrors) { Write-Output $seraphErrors }
    if ($seraphProcess.ExitCode -ne 0) { throw "$Program failed with exit $($seraphProcess.ExitCode)" }
}
$seraphCmakeArgs = @('-S', '.', '-B', 'build', '-G', 'Visual Studio 17 2022', '-A', 'x64')
if ($OraclePython) { $seraphCmakeArgs += "-DPython3_EXECUTABLE=$OraclePython" }
if ($OracleFixtures) { $seraphCmakeArgs += "-DSERAPH_ORACLE_FIXTURES=$OracleFixtures" }
Invoke-SeraphNative cmake $seraphCmakeArgs
Invoke-SeraphNative cmake @('--build', 'build', '--config', 'Release')
Invoke-SeraphNative ctest @('--test-dir', 'build', '-C', 'Release', '--output-on-failure')
if ($Retail) {
    Invoke-SeraphNative (Join-Path $PSScriptRoot 'build/Release/seraph_tests.exe') @((Join-Path $PSScriptRoot '../Android/proper_obb'))
    Invoke-SeraphNative (Join-Path $PSScriptRoot 'build/Release/seraph_field_tests.exe') @((Join-Path $PSScriptRoot '../Android/proper_obb'))
    Invoke-SeraphNative (Join-Path $PSScriptRoot 'build/Release/seraph_walk_tests.exe') @((Join-Path $PSScriptRoot '../Android/proper_obb'))
    Invoke-SeraphNative (Join-Path $PSScriptRoot 'build/Release/seraph_collision_tests.exe') @((Join-Path $PSScriptRoot 'tests/fixtures/field_collision_arm.txt'), (Join-Path $PSScriptRoot '../Android/proper_obb'))
    Invoke-SeraphNative (Join-Path $PSScriptRoot 'build/Release/seraph_actor_tests.exe') @((Join-Path $PSScriptRoot 'tests/fixtures/field_actor_arm.txt'), (Join-Path $PSScriptRoot '../Android/proper_obb'))
}
