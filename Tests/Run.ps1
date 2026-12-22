#requires -Version 7.0
param([string]$Compiler)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$out = Join-Path $root 'Intermediate\RulesTests'
New-Item -ItemType Directory -Force -Path $out | Out-Null
$binary = Join-Path $out 'LastwatchRulesTests.exe'
$sources = @((Join-Path $PSScriptRoot 'Rules.cpp'), (Join-Path $root 'Source\Lastwatch\WatchGame.cpp'))
$original = [Environment]::GetEnvironmentVariables('Process')
Push-Location -LiteralPath $out
try {
    # Prefer MSVC, including an existing Build Tools installation outside PATH.
    if (!$Compiler -or [IO.Path]::GetFileNameWithoutExtension($Compiler) -eq 'cl') {
        $finder = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
        if (!$env:VCToolsInstallDir -and (Test-Path -LiteralPath $finder)) {
            $install = & $finder -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
            if ($install) {
                $env:VSCMD_SKIP_SENDTELEMETRY = '1'
                Import-Module (Join-Path $install 'Common7\Tools\Microsoft.VisualStudio.DevShell.dll') -Scope Local
                Enter-VsDevShell -VsInstallPath $install -SkipAutomaticLocation -Arch amd64 -HostArch amd64 -DevCmdArguments '-no_logo' | Out-Null
            }
        }
        if (!$Compiler) {
            $Compiler = if (Get-Command cl.exe -CommandType Application -ErrorAction SilentlyContinue) { 'cl.exe' } else { 'g++.exe' }
        }
    }
    $compilerPath = (Get-Command -Name $Compiler -CommandType Application | Select-Object -First 1).Source
    $env:Path = (Split-Path -Parent $compilerPath) + ';' + $env:Path
    if ([IO.Path]::GetFileName($compilerPath) -eq 'cl.exe') {
        & $compilerPath /nologo /std:c++17 /EHsc /W4 /O1 /utf-8 @sources "/Fe$binary"
    } else {
        & $compilerPath -std=c++17 -Wall -Wextra -pedantic -O1 @sources -o $binary
    }
    if ($LASTEXITCODE -ne 0) { throw "Rules compilation failed with exit code $LASTEXITCODE" }
    & $binary
    if ($LASTEXITCODE -ne 0) { throw "Rules tests failed with exit code $LASTEXITCODE" }
    $navigation = Join-Path $PSScriptRoot 'ValleyTests.cpp'
    $valleyBinary = Join-Path $out 'LastwatchValleyTests.exe'
    if ([IO.Path]::GetFileName($compilerPath) -eq 'cl.exe') {
        & $compilerPath /nologo /std:c++17 /EHsc /W4 /O1 /utf-8 $navigation "/Fe$valleyBinary"
    } else {
        & $compilerPath -std=c++17 -Wall -Wextra -pedantic -O1 $navigation -o $valleyBinary
    }
    if ($LASTEXITCODE -ne 0) { throw "Valley compilation failed with exit code $LASTEXITCODE" }
    & $valleyBinary
    if ($LASTEXITCODE -ne 0) { throw "Valley tests failed with exit code $LASTEXITCODE" }
}
finally {
    Pop-Location
    # DevShell changes only this process. Restore the calling shell as well.
    foreach ($key in [Environment]::GetEnvironmentVariables('Process').Keys) {
        if (!$original.ContainsKey($key)) { [Environment]::SetEnvironmentVariable($key, $null, 'Process') }
    }
    foreach ($key in $original.Keys) {
        if ([Environment]::GetEnvironmentVariable($key, 'Process') -cne $original[$key]) {
            [Environment]::SetEnvironmentVariable($key, $original[$key], 'Process')
        }
    }
}
