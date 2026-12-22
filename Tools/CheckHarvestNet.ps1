#requires -Version 7.0
# Real-time two-controller run, using an existing Development build. Only the
# listener owns the simulation. This script observes logs and never drives UE
# via the desktop, a console connection, saved games or debug commands.
[CmdletBinding()]
param(
    [ValidateRange(10000,29999)][int]$Port = 18871,
    [ValidateRange(70,600)][int]$TimeoutSeconds = 160,
    [string]$EngineRoot,
    [string]$PackageRoot
)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$project = Join-Path $root 'Lastwatch.uproject'
$prefix = @()
if ($PackageRoot) {
    $mode = 'Development package'
    $app = Join-Path (Resolve-Path -LiteralPath $PackageRoot).Path 'Lastwatch\Binaries\Win64\Lastwatch.exe'
} else {
    $mode = 'UnrealEditor-Cmd'
    $version = (Get-Content -LiteralPath $project -Raw | ConvertFrom-Json).EngineAssociation
    $candidates = @()
    if ($EngineRoot) {
        $candidates += $EngineRoot
    } else {
        $manifest = Join-Path $env:ProgramData 'Epic\UnrealEngineLauncher\LauncherInstalled.dat'
        if (Test-Path -LiteralPath $manifest) {
            $list = (Get-Content -LiteralPath $manifest -Raw | ConvertFrom-Json).InstallationList
            $candidates += @($list | Where-Object AppName -eq "UE_$version" | ForEach-Object InstallLocation)
        }
        $candidates += @((Join-Path $HOME "Epic Games\UE_$version"),(Join-Path $env:ProgramFiles "Epic Games\UE_$version"))
    }
    $app = $candidates | ForEach-Object { Join-Path $_ 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe' } |
        Where-Object { Test-Path -LiteralPath $_ -PathType Leaf } | Select-Object -First 1
    $prefix = @('"' + $project + '"') + @('-game')
}
if (!$app -or !(Test-Path -LiteralPath $app -PathType Leaf)) {
    throw 'Supply an existing development -PackageRoot or matching editor -EngineRoot.'
}

$start = [DateTime]::UtcNow
$deadline = $start.AddSeconds($TimeoutSeconds)
$folder = Join-Path $root ('Saved\Checks\HarvestNet-' + $start.ToString('yyyyMMdd-HHmmss-fff'))
New-Item -ItemType Directory -Path $folder | Out-Null
$children = [Collections.Generic.List[object]]::new()
$gate = [Threading.Mutex]::new($false,"Local\LastwatchLoopback_$Port")
$locked = $false
$failure = 'LASTWATCH HARVESTNET FAIL|LASTWATCH started seed 0\b|Lastwatch joined slot [2-9]|Lastwatch rejected an incomplete world update|Lastwatch could not encode a valid snapshot|Fatal error:|Assertion failed:|Ensure condition failed:'
$signals = "$failure|LASTWATCH HARVESTNET|LASTWATCH HARVEST STUDY|Lastwatch party (host|client) ready|LASTWATCH started seed|IpNetDriver listening|Created socket for bind address|LogNet: Browse: 127\."

function Start-HarvestParticipant([string]$Role) {
    $base = Join-Path $folder $Role
    $work = Join-Path $base 'Work'
    $userDir = Join-Path $base 'Profile'
    New-Item -Path $work,$userDir -ItemType Directory -Force | Out-Null
    $log = Join-Path $base 'engine.log'
    $flags = $prefix + @('-WatchRoomProbe','-WatchSeededNet','-WatchHarvestNet',
        "-WatchPort=$Port",'-NoSteam','-NoMessaging','-MULTIHOME=127.0.0.1','-nullrhi','-NoSound',
        '-NoSplash','-unattended','-NoP4','-NoLiveCoding','-NoLoadingScreen','-NoPause','-NoStartupMovies',
        '-NoShaderCompile','-NoCrashDialog','-NoTraceServer','-UTCLogTimes','-ForceLogFlush','-NoSync',
        '-LogCmds="LogNet Log"','-ExecCmds="t.MaxFPS 60"',('-UserDir="' + $userDir.Replace('\','/') + '/"'),
        ('-abslog="' + $log + '"'))
    if ($Role -eq 'Listen') {
        if ($children.Count) { throw 'Only one listener per check.' }
        $flags += '-WatchRoomHost'
    }
    $process = Start-Process -FilePath $app -ArgumentList $flags -WindowStyle Hidden -WorkingDirectory $work -PassThru
    $item = [pscustomobject]@{ role=$Role; process=$process; log=$log; size=-1; events='' }
    $children.Add($item)
    return $item
}

function Update-HarvestLogs {
    foreach ($item in $children) {
        if (!(Test-Path -LiteralPath $item.log)) { continue }
        $size = (Get-Item -LiteralPath $item.log).Length
        if ($size -eq $item.size) { continue }
        $item.size = $size
        $lines = Select-String -LiteralPath $item.log -Pattern $signals
        $item.events = $lines.Line -join [Environment]::NewLine
        $issue = $lines | Where-Object Line -Match $failure | Select-Object -First 1
        if ($issue) { throw "Failure in $($item.role) at $($item.log) $($issue.Line)" }
        if ($item.role -eq 'Peer' -and $item.events -match 'IpNetDriver listening on port|Lastwatch party host ready') {
            throw 'The guest opened a listener.'
        }
        foreach ($bind in [regex]::Matches($item.events,'Created socket for bind address: (\S+)')) {
            if ($bind.Groups[1].Value -notmatch '^127\.0\.0\.1:\d+$') { throw "Unexpected bind in $($item.role) log." }
        }
    }
}

function Wait-HarvestMarker($Participant,[string]$Pattern) {
    do {
        Update-HarvestLogs
        if ($Participant.events -match $Pattern) { return }
        if ($Participant.process.HasExited) { break }
        foreach ($item in $children) {
            if ($item.process.HasExited -and $item.events -notmatch 'LASTWATCH HARVESTNET PASS ') {
                throw "Premature exit in $($item.role). See $($item.log)"
            }
        }
        Start-Sleep -Milliseconds 650
    } while ([DateTime]::UtcNow -lt $deadline)
    throw "Missing '$Pattern' in $($Participant.log)"
}

function Read-HarvestEvidence($Participant,[int]$Slot) {
    $lines = @($Participant.events -split '\r?\n' | Where-Object { $_ -match 'LASTWATCH HARVESTNET ' })
    $timeline = @()
    foreach ($line in $lines) {
        $entry = [regex]::Match($line,'^\[(?<utc>\d{4}\.\d\d\.\d\d-\d\d\.\d\d\.\d\d:\d{3})\].*LASTWATCH HARVESTNET (?<event>[A-Z]+) (?<detail>.+)$')
        if (!$entry.Success) { throw "Invalid UTC marker in $($Participant.log)" }
        $fields = [ordered]@{ utc=$entry.Groups['utc'].Value; event=$entry.Groups['event'].Value }
        foreach ($kv in [regex]::Matches($entry.Groups['detail'].Value,'(?<key>\w+)=(?<val>-?\d+(?:\.\d+)?)')) {
            $fields[$kv.Groups['key'].Value] = [double]::Parse($kv.Groups['val'].Value,[cultureinfo]::InvariantCulture)
        }
        if (!$fields.Contains('slot') -or $fields.slot -ne $Slot) { throw "Wrong owner in $line" }
        $timeline += [pscustomobject]$fields
    }
    $sequence = 'BEGIN AXES ROAD PINE NICK TIMBER VEIN CHIP ORE RETURN EAST CACHE PRY HOARD TALLY WEST BRAM CUT MINE CANCEL RECUT REMINE GATE BUILD PLATE STOW PASS'
    if (($timeline.event -join ' ') -ne $sequence) { throw "Incomplete observation sequence in $($Participant.log)" }
    $at = @{}
    foreach ($entry in $timeline) { $at[$entry.event] = $entry }
    if ($at.BEGIN.seed -lt 1 -or $at.PASS.seed -ne $at.BEGIN.seed -or
        $at.PASS.recipient -notin 0,1 -or $at.PASS.checks -lt 60 -or
        $at.PASS.maxBytes -lt 1 -or $at.PASS.maxBytes -gt 1100) {
        throw "Unproven town, recipient or transport outcome in $($Participant.log)"
    }
    $who = $at.PASS.recipient
    $expected = @{
        BEGIN  = @{host=1-$Slot; peers=2; loopback=1}
        AXES   = @{sent=1; hostTool=12; guestTool=12; pine=0; vein=0; chest=0; wood=2; iron=0}
        NICK   = @{sent=$Slot; pine=1; hostShots=0; guestShots=1; guestHit=1; wood=2}
        TIMBER = @{sent=1; pine=2; hostShots=1; guestShots=2; wood=5; iron=0}
        CHIP   = @{sent=1-$Slot; vein=1; hostShots=2; guestShots=2; hostHit=1; iron=0}
        ORE    = @{sent=1; vein=2; hostShots=3; guestShots=3; wood=5; iron=2}
        PRY    = @{sent=$Slot; chest=1; iron=2; hostCharges=0; guestCharges=0}
        HOARD  = @{sent=1; chest=2; iron=3; hostCharges=4; guestCharges=4; recipient=$who}
        TALLY  = @{sent=[int]($Slot -eq $who); chest=2; iron=3; hostCharges=4; guestCharges=4; recipient=$who}
        BRAM   = @{order=0; iron=3; wood=5}
        CUT    = @{sent=1-$Slot; order=1}
        MINE   = @{sent=$Slot; order=2}
        CANCEL = @{sent=1-$Slot; order=0}
        RECUT  = @{sent=$Slot; order=1}
        REMINE = @{sent=1-$Slot; order=2}
        GATE   = @{gate=0; wood=5; iron=3}
        BUILD  = @{sent=$Slot; gate=60; wood=3; iron=3}
        PLATE  = @{sent=1-$Slot; gate=120; wood=3; iron=2}
        STOW   = @{sent=1; pine=2; vein=2; chest=2; gate=120; wood=3; iron=2; order=2; hostTool=0; guestTool=0
                   hostShots=3; guestShots=3; hostCharges=4; guestCharges=4}
        PASS   = @{hostAmmo=12; guestAmmo=12}
    }
    foreach ($name in $expected.Keys) {
        foreach ($key in $expected[$name].Keys) {
            if ($at[$name].$key -ne $expected[$name][$key]) {
                throw "Unexpected $name $key in $($Participant.log)"
            }
        }
    }
    foreach ($hit in $at.TIMBER,$at.ORE) {
        if ($hit.hostHit + $hit.guestHit -ne 1) { throw "Expected a single credited hit at $($hit.event)." }
    }
    # Only the server can guarantee sampling both sub-130 ms blade windows.
    if ($Slot -eq 0 -and ($at.TIMBER.overlap -ne 1 -or $at.ORE.overlap -ne 3 -or $at.PASS.overlap -ne 3)) {
        throw 'The server did not witness both competing swings on each final strike.'
    }
    foreach ($item in $timeline[1..($timeline.Count-2)]) {
        if ($item.delivered -ne 0 -or $item.wood -ne (2+3*[int]($item.pine -eq 2)-2*[int]($item.gate -gt 0)) -or
            $item.iron -ne (2*[int]($item.vein -eq 2)+[int]($item.chest -eq 2)-[int]($item.gate -eq 120)) -or
            $item.hostCharges -ne (4*[int]($item.chest -eq 2)) -or $item.guestCharges -ne $item.hostCharges) {
            throw "Public stock discrepancy or early order delivery at $($item.event)."
        }
    }
    return [pscustomobject]@{role=$Participant.role; processId=$Participant.process.Id; timeline=$timeline; final=$at.PASS}
}

try {
    try { $locked = $gate.WaitOne(0) } catch [Threading.AbandonedMutexException] { $locked=$true }
    if (!$locked) { throw "Another local test owns port $Port. Choose a distinct port." }
    $bound = [Net.NetworkInformation.IPGlobalProperties]::GetIPGlobalProperties().GetActiveUdpListeners()
    if ($bound.Port -contains $Port) { throw "UDP port $Port is already in use." }
    Write-Host "Harvest check in $folder on 127.0.0.1 port $Port"
    $listener = Start-HarvestParticipant 'Listen'
    Wait-HarvestMarker $listener "Created socket for bind address: 127\.0\.0\.1:$Port\b"
    Wait-HarvestMarker $listener "IpNetDriver listening on port $Port\b"
    Wait-HarvestMarker $listener 'LASTWATCH HARVEST STUDY listening for loopback client'
    Wait-HarvestMarker $listener 'LASTWATCH started seed [1-9]\d* story 0 roster 1\b'
    Wait-HarvestMarker $listener 'Lastwatch party host ready'
    $guest = Start-HarvestParticipant 'Peer'
    Wait-HarvestMarker $guest "LogNet: Browse: 127\.0\.0\.1:$Port\b"
    Wait-HarvestMarker $guest 'Lastwatch party client ready\. Assigned slot 1\.'
    foreach ($stage in 'BEGIN','TIMBER','ORE','HOARD','CANCEL','REMINE','PLATE','STOW') {
        foreach ($item in $children) { Wait-HarvestMarker $item "LASTWATCH HARVESTNET $stage slot=\d " }
    }
    Wait-HarvestMarker $guest 'LASTWATCH HARVESTNET PASS slot=1 '
    Wait-HarvestMarker $listener 'LASTWATCH HARVESTNET PASS slot=0 '
    foreach ($item in $children) {
        $remaining = [int][Math]::Max(0.0,($deadline-[DateTime]::UtcNow).TotalMilliseconds)
        if (!$item.process.WaitForExit([Math]::Min(45000,$remaining)) -or $item.process.ExitCode -ne 0) {
            throw "$($item.role) did not exit cleanly."
        }
    }
    Update-HarvestLogs
    $server = Read-HarvestEvidence $listener 0
    $client = Read-HarvestEvidence $guest 1
    if ($server.final.seed -ne $client.final.seed -or $server.processId -eq $client.processId -or
        $listener.events -notmatch "LASTWATCH started seed $($server.final.seed) story 0 roster 1\b") {
        throw 'Both sides must run in the same hosted valley as separate processes.'
    }
    foreach ($i in 1..($server.timeline.Count-2)) {
        foreach ($key in 'pine','vein','chest','order','delivered','wood','iron','gate','hostTool','guestTool',
                         'hostShots','guestShots','hostHit','guestHit','hostCharges','guestCharges','recipient') {
            if ($null -eq $server.timeline[$i].$key -or $server.timeline[$i].$key -ne $client.timeline[$i].$key) {
                throw "Divergent $key at $($server.timeline[$i].event)."
            }
        }
    }
    $evidence = [ordered]@{
        result='PASS'; mode=$mode; started=$start.ToString('o'); completed=[DateTime]::UtcNow.ToString('o')
        address='127.0.0.1'; port=$Port; transport='Unreal IP loopback'; steam=$false
        seed=$server.final.seed; participants=@($server,$client)
        checks=@('both axes equipped','guest first cut','two competing final swings yield three timber',
            'both picks ready','host first chip','two competing final swings yield two iron',
            'one coffer opened by both','only one iron and four charges per watcher',
            'both players read the tally','host and guest change and cancel the same order',
            'no delivery before dawn','guest builds with timber','host plates with shared iron',
            'second use of full gate costs nothing','both rifles restored with full magazines')
    }
    $evidence | ConvertTo-Json -Depth 6 | Set-Content -LiteralPath (Join-Path $folder 'evidence.json') -Encoding utf8
    Write-Output "PASS  Both peers saw a single reward per worksite, shared orders and one iron spent on the gate. Evidence in $folder"
}
catch {
    $_.Exception.Message | Set-Content -LiteralPath (Join-Path $folder 'failure.txt') -Encoding utf8
    throw
}
finally {
    foreach ($item in $children) {
        if (!$item.process.HasExited -and !$item.process.WaitForExit(3000)) {
            $item.process.Kill()
            $null = $item.process.WaitForExit(10000)
        }
        $item.process.Dispose()
    }
    if ($locked) { $gate.ReleaseMutex() }
    $gate.Dispose()
}
