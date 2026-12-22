# An explicit, short Steam check for the current user's private playtest.
# It never types a code, sends an invite or tries to connect to another user.
[CmdletBinding()]
param([Parameter(Mandatory)][string]$Folder)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$folderPath = (Resolve-Path -LiteralPath $Folder).Path
$app = Join-Path $folderPath 'Lastwatch.exe'
if (!(Test-Path -LiteralPath $app)) { throw 'Missing packaged game launcher.' }
if (!(Get-Process -Name steam -ErrorAction SilentlyContinue)) { throw 'Steam is closed. No check started.' }
$active = Get-ItemProperty -LiteralPath 'HKCU:\Software\Valve\Steam\ActiveProcess'
if (!$active.ActiveUser) { throw 'Steam has no active session. No check started.' }
$steam = Get-ItemProperty -LiteralPath 'HKCU:\Software\Valve\Steam'
if ($steam.RunningAppID) { throw 'Another Steam application is active. Skipping the check to avoid interrupting it.' }
$log = Join-Path $root ('Saved\Checks\Steam-' + (Get-Date -Format 'yyyyMMdd-HHmmss-fff') + '.log')
$flags = @('-WatchSteamProbe','-nullrhi','-nosound','-nosplash','-NoStartupMovies','-unattended',
    '-NoCrashDialog','-NoLogTimes','-ForceLogFlush','-ExecCmds="t.MaxFPS 60"',"-abslog=""$log""")
$instance = Start-Process -FilePath $app -WorkingDirectory $folderPath -WindowStyle Hidden -ArgumentList $flags -PassThru
try {
    if (!$instance.WaitForExit(85000)) {
        $instance.Kill($true)
        throw 'Steam probe timed out.'
    }
    Write-Output "Steam check log $log"
    if (!(Test-Path -LiteralPath $log)) { throw 'Game did not start.' }
    $lines = Select-String -LiteralPath $log -Pattern 'LASTWATCH STEAM|: Error:|Fatal error:|Ensure condition failed'
    foreach ($line in $lines) {
        if ($line.Line -match 'LASTWATCH STEAM') { Write-Output $line.Line }
    }
    if ($instance.ExitCode -ne 0 -or !$lines -or ($lines | Where-Object Line -Match 'Error:|Fatal error:|Ensure condition failed') -or
        !($lines | Where-Object Line -Match 'LASTWATCH STEAM PASS')) {
        throw 'Steam readiness check did not pass.'
    }
} finally {
    $instance.Dispose()
}
