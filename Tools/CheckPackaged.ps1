# Verify the packaged Win64 launcher without taking over a user's desktop.
[CmdletBinding()]
param(
    [string]$Folder = (Join-Path (Split-Path -Parent $PSScriptRoot) 'Builds\Windows'),
    [ValidateRange(1,65535)][int]$Port = 17777,
    [ValidateSet(1080,1440,2160)][int]$Height = 1080,
    [ValidateSet(0,60)][int]$FrameCap = 60,
    [switch]$Profile,
    [switch]$Pacing,
    [switch]$ExpectCompanion,
    [switch]$ExpectParty,
    [switch]$NetworkOnly,
    [switch]$NetworkMotion,
    [ValidateRange(0,20)][int]$LossPct = 0,
    [ValidateRange(0,100)][int]$LatencyMs = 0,
    [switch]$VisualOnly
)
$ErrorActionPreference = 'Stop'
if ($NetworkMotion) {
    if ($VisualOnly -or $ExpectCompanion -or $Pacing) { throw 'Run the network motion check separately.' }
    $NetworkOnly = $ExpectParty = $true
} elseif ($LossPct -or $LatencyMs) { throw 'Packet simulation is only supported with -NetworkMotion.' }
$folderPath = (Resolve-Path -LiteralPath $Folder).Path
$app = Join-Path $folderPath 'Lastwatch.exe'
$logs = Join-Path (Split-Path -Parent $PSScriptRoot) ('Saved\Checks\Win64-' + (Get-Date -Format 'yyyyMMdd-HHmmss-fff'))
New-Item -Path $logs -ItemType Directory -Force | Out-Null
Write-Output "Checking $app"
Write-Output "Logs in $logs"

function Start-WatchProbe([string]$RoleName,[string[]]$Flags) {
    $file = Join-Path $logs "$RoleName.log"
    $commands = "t.MaxFPS $FrameCap,r.ScreenPercentage 100"
    if ($RoleName -eq 'Pacing') {
        $commands = 't.MaxFPS 0,r.VSync 0,r.ScreenPercentage 100,r.SecondaryScreenPercentage.GameViewport 100,r.DynamicRes.OperationMode 0'
    }
    if ($RoleName -eq 'Solo' -and $Profile) { $commands += ',csvprofile frames=420' }
    $allFlags = $Flags + @('-NoSteam','-nosound','-nosplash','-NoStartupMovies','-unattended','-NoCrashDialog',
        '-NoLogTimes','-ForceLogFlush',"-ExecCmds=""$commands""","-abslog=""$file""")
    Start-Process -FilePath $app -WorkingDirectory $folderPath -WindowStyle Hidden -ArgumentList $allFlags -PassThru
}
function Wait-WatchStage([System.Diagnostics.Process]$Instance,[string]$RoleName,[string]$Pattern) {
    $file = Join-Path $logs "$RoleName.log"
    $stop = (Get-Date).AddSeconds(100)
    while ((Get-Date) -lt $stop) {
        if ((Test-Path -LiteralPath $file) -and (Select-String -LiteralPath $file -Pattern $Pattern -Quiet)) { return }
        if ($Instance.HasExited) { break }
        Start-Sleep -Milliseconds 300
    }
    if (Test-Path -LiteralPath $file) { Get-Content -LiteralPath $file -Tail 12 | Write-Host }
    throw "Missing $RoleName result '$Pattern'. See $file"
}
function Confirm-WatchExit([System.Diagnostics.Process]$Instance,[string]$RoleName) {
    if (!$Instance.WaitForExit(45000) -or $Instance.ExitCode -ne 0) { throw "$RoleName did not exit cleanly." }
    $file = Join-Path $logs "$RoleName.log"
    $errorsFound = Select-String -LiteralPath $file -Pattern ': Error:|Fatal error:|Ensure condition failed'
    if ($errorsFound) { $errorsFound | Select-Object -First 5 | Write-Output; throw "$RoleName reported a runtime error" }
}

$children = @()
try {
    if (!$NetworkOnly) {
        $startTime = Get-Date
        $width = [int]($Height * 16 / 9)
        if ($Pacing) {
            $study = Start-WatchProbe 'Pacing' @('-RenderOffScreen','-windowed',"-ResX=$width","-ResY=$Height",
                '-ForceRes','-NoVSync','-WatchPacing','-corelimit=12')
            $children += $study
            Wait-WatchStage $study 'Pacing' 'LASTWATCH PACING PASS'
            Confirm-WatchExit $study 'Pacing'
            (Select-String -LiteralPath (Join-Path $logs 'Pacing.log') -Pattern 'LASTWATCH (PIPELINES|TRANSITION|TOWN ready|TERRAIN ready|TRAVEL|PACING)').Line
        }
        $solo = Start-WatchProbe 'Solo' @('-RenderOffScreen','-windowed',"-ResX=$width","-ResY=$Height",'-ForceRes','-WatchControls')
        $children += $solo
        Wait-WatchStage $solo 'Solo' 'LASTWATCH CONTROLS PASS'
        Confirm-WatchExit $solo 'Solo'
        $frames = @('Day','Night','Sight')
        if ($ExpectCompanion) {
            $frames += 'Pip'
            if (!(Select-String -LiteralPath (Join-Path $logs 'Solo.log') -Pattern 'LASTWATCH COMPANION PASS' -Quiet)) {
                throw 'Missing in-game bond and Guard confirmation.'
            }
        }
        foreach ($name in $frames) {
            $image = Get-Item -LiteralPath (Join-Path $folderPath "Lastwatch\Saved\Screenshots\Watch\$name.png")
            if ($image.LastWriteTime -lt $startTime -or !$image.Length) { throw "Missing updated $name frame." }
            $header = [byte[]]::new(24)
            $stream = $image.OpenRead()
            try { $read = $stream.Read($header,0,24) } finally { $stream.Dispose() }
            if ($read -ne 24 -or [Text.Encoding]::ASCII.GetString($header,1,3) -ne 'PNG' -or
                [Net.IPAddress]::NetworkToHostOrder([BitConverter]::ToInt32($header,16)) -ne $width -or
                [Net.IPAddress]::NetworkToHostOrder([BitConverter]::ToInt32($header,20)) -ne $Height) {
                throw "Unexpected image size or format in $name. Expected ${width}x$Height PNG."
            }
        }
        Write-Output "PASS  Solo gameplay controls and $($frames.Count) ${width}x$Height offscreen frames"
    }
    if (!$VisualOnly) {
        $flags = @('-WatchNetProbe','-MULTIHOME=127.0.0.1')
        if ($NetworkMotion) {
            $flags += @('-WatchNetMotion','-RenderOffScreen','-windowed','-ResX=960','-ResY=540','-ForceRes',
                '-corelimit=12','-NoVSync',"-PktLoss=$LossPct","-PktLag=$LatencyMs")
        } else { $flags += '-nullrhi' }
        if ($ExpectParty) {
            if ($Port -lt 10000 -or $Port -gt 29999) { throw 'Room tests require a port from 10000 to 29999.' }
            $flags += @('-WatchRoomProbe',"-WatchPort=$Port")
            $server = Start-WatchProbe 'Host' ($flags + '-WatchRoomHost')
        } else {
            $server = Start-WatchProbe 'Host' (@('/Engine/Maps/Entry?listen',"-port=$Port") + $flags)
        }
        $children += $server
        Wait-WatchStage $server 'Host' "IpNetDriver listening on port $Port\b"
        Wait-WatchStage $server 'Host' 'Lastwatch first person ready'
        if ($ExpectParty) {
            Wait-WatchStage $server 'Host' 'Lastwatch party host ready'
            $client = Start-WatchProbe 'Client' $flags
        } else {
            $client = Start-WatchProbe 'Client' (@("127.0.0.1:$Port") + $flags)
        }
        $children += $client
        if ($ExpectParty) { Wait-WatchStage $client 'Client' 'Lastwatch party client ready' }
        $marker = if ($NetworkMotion) { 'LASTWATCH NET MOTION PASS' } else { 'LASTWATCH NETWORK PASS' }
        Wait-WatchStage $client 'Client' "$marker slot=1"
        Wait-WatchStage $server 'Host' "$marker slot=0"
        Confirm-WatchExit $client 'Client'
        Confirm-WatchExit $server 'Host'
        if ($NetworkMotion) {
            foreach ($roleName in 'Host','Client') {
                $file = Join-Path $logs "$roleName.log"
                if (($LossPct -and !(Select-String -LiteralPath $file -Pattern "PktLoss set to $LossPct\b" -Quiet)) -or
                    ($LatencyMs -and !(Select-String -LiteralPath $file -Pattern "PktLag set to $LatencyMs\b" -Quiet))) {
                    throw "$roleName did not confirm packet simulation."
                }
                (Select-String -LiteralPath $file -Pattern $marker).Line
            }
            return
        }
        if ($ExpectCompanion) {
            foreach ($roleName in 'Host','Client') {
                if (!(Select-String -LiteralPath (Join-Path $logs "$roleName.log") -Pattern 'NETWORK PASS .*Pip=Scout1 charges=12' -Quiet)) {
                    throw "Missing $roleName companion sync confirmation."
                }
            }
            Write-Output 'PASS  Both peers observed the same bond, Scout upgrade and charge bonus'
        }
        Write-Output 'PASS  Two local Win64 instances, listen host and remote client, night vote, shared harvest and confirmed kill'
    }
} finally {
    foreach ($child in $children) {
        if (!$child.HasExited -and !$child.WaitForExit(6000)) {
            $child.Kill($true)
            $child.WaitForExit(10000) | Out-Null
        }
        $child.Dispose()
    }
}
