#requires -Version 7.0
param(
    [ValidateRange(2,240)] [int]$Seconds = 30,
    [string]$ProbeDirectory,
    [switch]$World,
    [string]$Compiler
)

# No engine or sound device. Each run renders in one process on one CPU thread.
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$build = Join-Path $root 'Intermediate\MusicTests'
$exe = Join-Path $build 'RenderScore.exe'
New-Item -ItemType Directory -Force -Path $build | Out-Null
if ($ProbeDirectory) { $ProbeDirectory = (Resolve-Path -LiteralPath $ProbeDirectory).Path }
$source = @((Join-Path $PSScriptRoot 'RenderScore.cpp'),(Join-Path $root 'Source\Lastwatch\WatchScore.cpp'))
$source += Join-Path $root 'Source\Lastwatch\WorldFoley.cpp'
$before = [Environment]::GetEnvironmentVariables('Process')
Push-Location -LiteralPath $root
try {
    if (!$Compiler -or [IO.Path]::GetFileNameWithoutExtension($Compiler) -eq 'cl') {
        $finder = Join-Path ([Environment]::GetFolderPath('ProgramFilesX86')) 'Microsoft Visual Studio\Installer\vswhere.exe'
        if (!$env:VCToolsInstallDir -and (Test-Path -LiteralPath $finder)) {
            $vs = & $finder -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
            if ($vs) {
                $env:VSCMD_SKIP_SENDTELEMETRY = '1'
                Import-Module (Join-Path $vs 'Common7\Tools\Microsoft.VisualStudio.DevShell.dll') -Scope Local
                Enter-VsDevShell -VsInstallPath $vs -SkipAutomaticLocation -Arch amd64 -HostArch amd64 -DevCmdArguments '-no_logo' | Out-Null
            }
        }
        if (!$Compiler) {
            $Compiler = if (Get-Command cl.exe -CommandType Application -ErrorAction SilentlyContinue) { 'cl.exe' } else { 'g++.exe' }
        }
    }
    $path = (Get-Command -Name $Compiler -CommandType Application | Select-Object -First 1).Source
    $env:Path = (Split-Path -Parent $path) + ';' + $env:Path
    if ([IO.Path]::GetFileName($path) -eq 'cl.exe') {
        & $path /nologo /std:c++17 /EHsc /W4 /O2 /utf-8 @source "/Fo$build\" "/Fe$exe"
    } else {
        & $path -std=c++17 -Wall -Wextra -pedantic -O2 @source -o $exe
    }
    if ($LASTEXITCODE -ne 0) { throw 'Could not compile the music checks' }
    if ($World) { & $exe --world }
    elseif ($ProbeDirectory) { & $exe --probe $ProbeDirectory }
    else { & $exe $Seconds }
    if ($LASTEXITCODE -ne 0) { throw 'Music checks failed' }
}
finally {
    Pop-Location
    foreach ($key in [Environment]::GetEnvironmentVariables('Process').Keys) {
        if (!$before.ContainsKey($key)) { [Environment]::SetEnvironmentVariable($key,$null,'Process') }
    }
    foreach ($key in $before.Keys) {
        if ([Environment]::GetEnvironmentVariable($key,'Process') -cne $before[$key]) {
            [Environment]::SetEnvironmentVariable($key,$before[$key],'Process')
        }
    }
}
