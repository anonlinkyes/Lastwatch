#requires -Version 7.0
# Offline, original seamless material baker. Uses the installed x64 compiler.
param([int]$Threads=5,[string]$Target="Build\ArtSource",[switch]$Sky,[switch]$World,[switch]$Hide,[switch]$Gear,[switch]$Pelt,[switch]$Mercy,[switch]$Signs,[switch]$Track,[switch]$Paper)
$ErrorActionPreference="Stop"
if ($Hide -and ($Sky -or $World)) { throw 'Bake -Hide separately from -Sky or -World.' }
if ($Gear -and ($Sky -or $World -or $Hide)) { throw 'Bake -Gear separately from other studies.' }
if ($Pelt -and ($Sky -or $World -or $Hide -or $Gear)) { throw 'Bake -Pelt separately from other studies.' }
if (($Gear -or $Pelt) -and !$PSBoundParameters.ContainsKey('Target')) { $Target='Saved\Checks\GearSource' }
$root=Split-Path -Parent $PSScriptRoot
$dest=Join-Path $root $Target
$bin=Join-Path $root ($Gear ? 'Saved\Checks\GearCompiler' : 'Intermediate\MaterialLab')
New-Item -Force -ItemType Directory -Path $dest,$bin | Out-Null
$previous=[Environment]::GetEnvironmentVariables('Process')
Push-Location -LiteralPath $bin
try {
    $vs=Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
    $install=& $vs -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    $env:VSCMD_SKIP_SENDTELEMETRY='1'
    Import-Module (Join-Path $install 'Common7\Tools\Microsoft.VisualStudio.DevShell.dll') -Scope Local
    Enter-VsDevShell -VsInstallPath $install -SkipAutomaticLocation -Arch amd64 -HostArch amd64 -DevCmdArguments '-no_logo' | Out-Null
    & cl.exe /nologo /O2 /fp:fast /std:c++17 /W4 /EHsc /utf-8 (Join-Path $PSScriptRoot 'MaterialLab.cpp') /Fe:MaterialLab.exe
    if ($LASTEXITCODE) { throw 'Material baker compilation failed.' }
    if ($Track) { & .\MaterialLab.exe $dest $Threads track }
    elseif ($Paper) { & .\MaterialLab.exe $dest $Threads paper }
    elseif ($Signs) { & .\MaterialLab.exe $dest $Threads signs }
    elseif ($Mercy) { & .\MaterialLab.exe $dest $Threads mercy }
    elseif ($Sky) { & .\MaterialLab.exe $dest $Threads sky }
    elseif ($World) { & .\MaterialLab.exe $dest $Threads world }
    elseif ($Hide) { & .\MaterialLab.exe $dest $Threads hide }
    elseif ($Pelt) { & .\MaterialLab.exe $dest $Threads pelt }
    elseif ($Gear) { & .\MaterialLab.exe $dest $Threads gear }
    else { & .\MaterialLab.exe $dest $Threads }
    if ($LASTEXITCODE) { throw 'Baker failed' }
} finally {
    Pop-Location
    foreach($k in [Environment]::GetEnvironmentVariables('Process').Keys) {
        if (!$previous.ContainsKey($k)) { [Environment]::SetEnvironmentVariable($k,$null,'Process') }
    }
    foreach($k in $previous.Keys) { [Environment]::SetEnvironmentVariable($k,$previous[$k],'Process') }
}
