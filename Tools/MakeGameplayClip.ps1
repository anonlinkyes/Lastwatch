#requires -Version 7.0
# Local H.264 review copy via the installed Windows SDK and Media Foundation.
param([Parameter(Mandatory)][string]$Motion,[ValidateSet('Morning','Hands','Catch','Pass','Reel','Final','Gaits','Attackers','Nightfall','Flight','Locker')][string]$Name='Hands',
    [int]$First=55,[int]$Last=515,[switch]$Gaits)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$src=(Resolve-Path -LiteralPath $Motion).Path
$bin=New-Item -Path (Join-Path $root 'Intermediate\Clip') -ItemType Directory -Force
$folder=New-Item -Path (Join-Path $root 'Docs\Previews') -ItemType Directory -Force
$out=Join-Path $folder.FullName ($Name+'.mp4')
if(Test-Path -LiteralPath $out){throw 'Clip already exists. Choose another review name.'}
Push-Location -LiteralPath $bin.FullName
try {
    $vs=Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
    $install=& $vs -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    $env:VSCMD_SKIP_SENDTELEMETRY='1'
    Import-Module (Join-Path $install 'Common7\Tools\Microsoft.VisualStudio.DevShell.dll') -Scope Local
    Enter-VsDevShell -VsInstallPath $install -SkipAutomaticLocation -Arch amd64 -HostArch amd64 -DevCmdArguments '-no_logo' | Out-Null
    & cl.exe /nologo /O2 /fp:fast /std:c++17 /W4 /EHsc /utf-8 (Join-Path $PSScriptRoot 'GameplayClip.cpp') /Fe:GameplayClip.exe mfplat.lib mfreadwrite.lib mfuuid.lib ole32.lib windowscodecs.lib
    if($LASTEXITCODE){throw 'Clip compiler failed'}
    if($Gaits){ & .\GameplayClip.exe $src 1 1800 $out Gaits }
    else{ & .\GameplayClip.exe $src $First $Last $out }
    if($LASTEXITCODE){throw 'Encoding or playback test failed'}
    Get-Item -LiteralPath $out | Format-List FullName,Length
}finally{Pop-Location}
