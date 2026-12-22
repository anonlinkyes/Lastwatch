#requires -Version 7.0
# Real-time two-controller run, using an existing Development build. Only the
# listener owns the simulation. This script observes logs and never drives UE
# via the desktop, a console connection, saved games or debug commands.
[CmdletBinding()]
param(
    [ValidateRange(10000,29999)][int]$Port = 18873,
    [ValidateRange(120,600)][int]$TimeoutSeconds = 225,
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
$folder = Join-Path $root ('Saved\Checks\PickupNet-' + $start.ToString('yyyyMMdd-HHmmss-fff'))
New-Item -ItemType Directory -Path $folder | Out-Null
$children = [Collections.Generic.List[object]]::new()
$gate = [Threading.Mutex]::new($false,"Local\LastwatchLoopback_$Port")
$locked = $false
$failure = 'LASTWATCH PICKUPNET FAIL|LASTWATCH started seed 0\b|Lastwatch joined slot [2-9]|Lastwatch rejected an incomplete world update|Lastwatch could not encode a valid snapshot|Fatal error:|Assertion failed:|Ensure condition failed:'
$signals = "$failure|LASTWATCH PICKUPNET|LASTWATCH PICKUP STUDY|Lastwatch party (host|client) ready|LASTWATCH started seed|IpNetDriver listening|Created socket for bind address|LogNet: Browse: 127\."

function Start-PickupParticipant([string]$Role) {
    $base = Join-Path $folder $Role
    $work = Join-Path $base 'Work'
    $userDir = Join-Path $base 'Profile'
    New-Item -Path $work,$userDir -ItemType Directory -Force | Out-Null
    $log = Join-Path $base 'engine.log'
    $flags = $prefix + @('-WatchRoomProbe','-WatchSeededNet','-WatchPickupNet',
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

function Update-PickupLogs {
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

function Wait-PickupMarker($Participant,[string]$Pattern) {
    do {
        Update-PickupLogs
        if ($Participant.events -match $Pattern) { return }
        if ($Participant.process.HasExited) { break }
        foreach ($item in $children) {
            if ($item.process.HasExited -and $item.events -notmatch 'LASTWATCH PICKUPNET PASS ') {
                throw "Premature exit in $($item.role). See $($item.log)"
            }
        }
        Start-Sleep -Milliseconds 650
    } while ([DateTime]::UtcNow -lt $deadline)
    throw "Missing '$Pattern' in $($Participant.log)"
}

function Read-PickupEvidence($Participant,[int]$Slot) {
    $lines = @($Participant.events -split '\r?\n' | Where-Object { $_ -match 'LASTWATCH PICKUPNET ' })
    $timeline = @()
    foreach ($line in $lines) {
        $entry = [regex]::Match($line,'^\[(?<utc>\d{4}\.\d\d\.\d\d-\d\d\.\d\d\.\d\d:\d{3})\].*LASTWATCH PICKUPNET (?<event>[A-Z]+) (?<detail>.+)$')
        if (!$entry.Success) { throw "Invalid UTC marker in $($Participant.log)" }
        $fields = [ordered]@{ utc=$entry.Groups['utc'].Value; event=$entry.Groups['event'].Value }
        foreach ($kv in [regex]::Matches($entry.Groups['detail'].Value,'(?<key>\w+)=(?<val>-?\d+(?:\.\d+)?)')) {
            $fields[$kv.Groups['key'].Value] = [double]::Parse($kv.Groups['val'].Value,[cultureinfo]::InvariantCulture)
        }
        if (!$fields.Contains('slot') -or $fields.slot -ne $Slot) { throw "Wrong owner in $line" }
        $timeline += [pscustomobject]$fields
    }
    $shared = 'GUEST VOTE WITHDRAW SECOND POUCH SPLIT DELIVER PETITION RECALL NIGHT HORN PASS'
    $sequence = if ($Slot -eq 0) { "OFFER POST FIRST $shared" } else { $shared }
    if (($timeline.event -join ' ') -ne $sequence) { throw "Incomplete observation sequence in $($Participant.log)" }
    $at = @{}
    $seed = $timeline[0].seed
    $prior = -1
    foreach ($entry in $timeline) {
        $at[$entry.event] = $entry
        if ($seed -lt 1 -or $entry.seed -ne $seed -or $entry.age -le $prior -or
            $entry.maxBytes -lt 1 -or $entry.maxBytes -gt 1100) {
            throw "Invalid seed, time or packet size at $($entry.event) in $($Participant.log)"
        }
        $prior = $entry.age
        $afterDusk = $entry.event -in 'NIGHT','HORN','PASS'
        $sounded = $entry.event -in 'HORN','PASS'
        $alone = $entry.event -in 'OFFER','POST','FIRST'
        if ($entry.peers -ne (2-[int]$alone) -or $entry.night -ne [int]$afterDusk -or
            $entry.horn -ne [int]$sounded -or $entry.rings -ne [int]$sounded -or
            $entry.recall -ne [int]($entry.event -eq 'RECALL')) {
            throw "Unexpected roster, recall, night or horn at $($entry.event) in $($Participant.log)"
        }
    }
    $expected = @{
        GUEST    = @{mail=3; hostVote=0; guestVote=0}
        VOTE     = @{mail=3; hostVote=0; guestVote=1; sent=$Slot}
        WITHDRAW = @{mail=3; hostVote=0; guestVote=0; sent=$Slot}
        SECOND   = @{mail=4; sent=$Slot}
        POUCH    = @{mail=5; sent=1-$Slot}
        SPLIT    = @{mail=5}
        DELIVER  = @{mail=6; sent=$Slot}
        PETITION = @{mail=6; hostVote=0; guestVote=1; sent=$Slot}
        RECALL   = @{mail=6; sent=1-$Slot}
        NIGHT    = @{mail=6; hostVote=0; guestVote=0; bands=15}
        HORN     = @{mail=6; bands=15}
        PASS     = @{mail=6; bands=15}
    }
    if ($Slot -eq 0) {
        $expected.OFFER = @{mail=1; sent=1}
        $expected.POST = @{mail=2; sent=1}
        $expected.FIRST = @{mail=3; sent=1}
        if ($at.FIRST.hostX -lt 60 -or [Math]::Abs($at.GUEST.hostX-$at.FIRST.hostX) -gt .45) {
            throw 'Host did not wait at the first letter for a late join.'
        }
    }
    foreach ($name in $expected.Keys) {
        foreach ($key in $expected[$name].Keys) {
            if ($at[$name].$key -ne $expected[$name][$key]) {
                throw "Unexpected $name $key in $($Participant.log)"
            }
        }
    }
    if ($at.GUEST.hostX -lt 60 -or $at.GUEST.guestX -gt 2.1 -or
        $at.SECOND.guestX -lt 98 -or $at.POUCH.hostX -lt 121 -or
        $at.SPLIT.hostX -lt 139 -or $at.SPLIT.guestX -gt 31 -or
        $at.DELIVER.hostX -lt 138 -or $at.DELIVER.guestX -gt 31 -or
        $at.RECALL.hostX -lt 132 -or $at.NIGHT.hostX -gt 31 -or $at.NIGHT.guestX -gt 31 -or
        $at.NIGHT.frames -lt 60 -or ($at.NIGHT.age-$at.RECALL.age) -lt 8 -or
        $at.HORN.outer -lt 3 -or ($at.PASS.age-$at.HORN.age) -lt 1.30 -or $at.PASS.checks -lt 100) {
        throw "Missing proof of the full round, delayed dusk or first horn in $($Participant.log)"
    }
    return [pscustomobject]@{role=$Participant.role; processId=$Participant.process.Id; timeline=$timeline; final=$at.PASS}
}

try {
    try { $locked = $gate.WaitOne(0) } catch [Threading.AbandonedMutexException] { $locked=$true }
    if (!$locked) { throw "Another local test owns port $Port. Choose a distinct port." }
    $bound = [Net.NetworkInformation.IPGlobalProperties]::GetIPGlobalProperties().GetActiveUdpListeners()
    if ($bound.Port -contains $Port) { throw "UDP port $Port is already in use." }
    Write-Host "Pickup check in $folder on 127.0.0.1 port $Port"
    $listener = Start-PickupParticipant 'Listen'
    Wait-PickupMarker $listener "Created socket for bind address: 127\.0\.0\.1:$Port\b"
    Wait-PickupMarker $listener "IpNetDriver listening on port $Port\b"
    Wait-PickupMarker $listener 'LASTWATCH PICKUP STUDY started slot=0 seed=[1-9]\d* loopback=1'
    Wait-PickupMarker $listener 'LASTWATCH started seed [1-9]\d* story 0 roster 1\b'
    Wait-PickupMarker $listener 'Lastwatch party host ready'
    # A genuine late join. Do not even start the second process until the
    # host has reached the first gorge stop and picked up its letter.
    Wait-PickupMarker $listener 'LASTWATCH PICKUPNET FIRST slot=0 .*peers=1 mail=3 '
    $guest = Start-PickupParticipant 'Peer'
    Wait-PickupMarker $guest "LogNet: Browse: 127\.0\.0\.1:$Port\b"
    Wait-PickupMarker $guest 'Lastwatch party client ready\. Assigned slot 1\.'
    foreach ($stage in 'GUEST','WITHDRAW','SECOND','POUCH','DELIVER','RECALL','NIGHT','HORN') {
        foreach ($item in $children) { Wait-PickupMarker $item "LASTWATCH PICKUPNET $stage slot=\d " }
    }
    Wait-PickupMarker $guest 'LASTWATCH PICKUPNET PASS slot=1 '
    Wait-PickupMarker $listener 'LASTWATCH PICKUPNET PASS slot=0 '
    foreach ($item in $children) {
        $remaining = [int][Math]::Max(0.0,($deadline-[DateTime]::UtcNow).TotalMilliseconds)
        if (!$item.process.WaitForExit([Math]::Min(45000,$remaining)) -or $item.process.ExitCode -ne 0) {
            throw "$($item.role) did not exit cleanly."
        }
    }
    Update-PickupLogs
    $server = Read-PickupEvidence $listener 0
    $client = Read-PickupEvidence $guest 1
    if ($server.final.seed -ne $client.final.seed -or $server.processId -eq $client.processId -or
        $listener.events -notmatch "LASTWATCH started seed $($server.final.seed) story 0 roster 1\b") {
        throw 'Both sides must run in the same hosted valley as separate processes.'
    }
    foreach ($i in 0..($client.timeline.Count-1)) {
        $authoritative = $server.timeline[$i+3]
        $observed = $client.timeline[$i]
        foreach ($key in 'event','seed','peers','mail','night','recall','horn','rings') {
            if ($null -eq $authoritative.$key -or $authoritative.$key -ne $observed.$key) {
                throw "Divergent $key at $($observed.event)."
            }
        }
        if ($observed.event -in 'GUEST','DELIVER','SPLIT','NIGHT') {
            foreach ($axis in 'hostX','guestX') {
                if ([Math]::Abs($authoritative.$axis - $observed.$axis) -gt .5) {
                    throw "Diverging $axis at $($observed.event)."
                }
            }
        }
    }
    $evidence = [ordered]@{
        result='PASS'; mode=$mode; started=$start.ToString('o'); completed=[DateTime]::UtcNow.ToString('o')
        address='127.0.0.1'; port=$Port; transport='Unreal IP loopback'; steam=$false
        seed=$server.final.seed; participants=@($server,$client)
        checks=@('Mira offers the round','host takes the route at the post','first letter before guest process starts',
            'guest joins at the beacon and sees host in the gorge','one vote then withdrawal leaves the road open',
            'guest reads the second letter','host collects the horn','remote coordinates beyond 128 metres',
            'guest returns manually and delivers','majority initiates recall','assisted return through four observed ranges',
            'night only after both are home','one horn activation when three live threats approach')
    }
    $evidence | ConvertTo-Json -Depth 6 | Set-Content -LiteralPath (Join-Path $folder 'evidence.json') -Encoding utf8
    Write-Output "PASS  Both peers saw the shared mail route, assisted return before dusk and one horn activation. Evidence in $folder"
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
