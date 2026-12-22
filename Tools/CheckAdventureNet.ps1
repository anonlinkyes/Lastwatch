#requires -Version 7.0
# Real-time two-controller run, using an existing Development build. Only the
# listener owns the simulation. This script observes logs and never drives UE
# via the desktop, a console connection, saved games or debug commands.
[CmdletBinding()]
param(
    [ValidateRange(10000,29999)][int]$Port = 18866,
    [ValidateRange(220,900)][int]$TimeoutSeconds = 380,
    [string]$EngineRoot,
    [string]$PackageRoot,
    [switch]$ContinueWatch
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

if ($ContinueWatch -and !$PSBoundParameters.ContainsKey('TimeoutSeconds')) { $TimeoutSeconds=690 }
$finished = if ($ContinueWatch) { 'LASTWATCH WAYLINE PASS ' } else { 'LASTWATCH ADVENTURE PASS ' }
$start = [DateTime]::UtcNow
$deadline = $start.AddSeconds($TimeoutSeconds)
$folder = Join-Path $root ('Saved\Checks\AdventureNet-' + $start.ToString('yyyyMMdd-HHmmss-fff'))
New-Item -ItemType Directory -Path $folder | Out-Null
$children = [Collections.Generic.List[object]]::new()
$gate = [Threading.Mutex]::new($false,"Local\LastwatchLoopback_$Port")
$locked = $false
$failure = 'LASTWATCH ADVENTURE FAIL|Lastwatch joined slot [2-9]|Lastwatch rejected an incomplete world update|Lastwatch could not encode a valid snapshot|Fatal error:|Assertion failed:|Ensure condition failed:'
$signals = "$failure|LASTWATCH ADVENTURE|LASTWATCH WAYLINE|LASTWATCH NETWORK EXIT|Lastwatch party (host|client) ready|LASTWATCH started seed|IpNetDriver listening|Created socket for bind address|LogNet: Browse: 127\."

function Start-AdventureParticipant([string]$Role) {
    $base = Join-Path $folder $Role
    $work = Join-Path $base 'Work'
    $userDir = Join-Path $base 'Profile'
    New-Item -Path $work,$userDir -ItemType Directory -Force | Out-Null
    $log = Join-Path $base 'engine.log'
    $flags = $prefix + @('-WatchRoomProbe','-WatchNetProbe','-WatchSeededNet','-WatchAdventureNet',
        "-WatchPort=$Port",'-NoSteam','-NoMessaging','-MULTIHOME=127.0.0.1','-nullrhi','-NoSound',
        '-NoSplash','-unattended','-NoP4','-NoLiveCoding','-NoLoadingScreen','-NoPause','-NoStartupMovies',
        '-NoShaderCompile','-NoCrashDialog','-UTCLogTimes','-ForceLogFlush','-NoSync',
        '-LogCmds="LogNet Log"','-ExecCmds="t.MaxFPS 60"',('-UserDir="' + $userDir.Replace('\','/') + '/"'),
        ('-abslog="' + $log + '"'))
    if ($ContinueWatch) { $flags += @('-ContinueWatch','-NoTraceServer') }
    if ($Role -eq 'Listen') {
        if ($children.Count) { throw 'Only one listener per check.' }
        $flags += '-WatchRoomHost'
    }
    $process = Start-Process -FilePath $app -ArgumentList $flags -WindowStyle Hidden -WorkingDirectory $work -PassThru
    $item = [pscustomobject]@{ role=$Role; process=$process; log=$log; size=-1; events='' }
    $children.Add($item)
    return $item
}

function Update-AdventureLogs {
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

function Wait-AdventureMarker($Participant,[string]$Pattern) {
    do {
        Update-AdventureLogs
        if ($Participant.events -match $Pattern) { return }
        if ($Participant.process.HasExited) { break }
        foreach ($item in $children) {
            if ($item.process.HasExited -and $item.events -notmatch $finished) {
                throw "Premature exit in $($item.role). See $($item.log)"
            }
        }
        Start-Sleep -Milliseconds 650
    } while ([DateTime]::UtcNow -lt $deadline)
    throw "Missing '$Pattern' in $($Participant.log)"
}

function Read-AdventureEvents($Participant,[int]$Slot,[string]$Track) {
    $lines = @($Participant.events -split '\r?\n' | Where-Object { $_ -match "LASTWATCH $Track " })
    $timeline = @()
    foreach ($line in $lines) {
        $entry = [regex]::Match($line,'^\[(?<utc>\d{4}\.\d\d\.\d\d-\d\d\.\d\d\.\d\d:\d{3})\].*LASTWATCH ' + $Track + ' (?<event>[A-Z]+) (?<detail>.+)$')
        if (!$entry.Success) { throw "Invalid UTC marker in $($Participant.log)" }
        $fields = [ordered]@{ utc=$entry.Groups['utc'].Value; event=$entry.Groups['event'].Value }
        foreach ($kv in [regex]::Matches($entry.Groups['detail'].Value,'(?<key>\w+)=(?<val>\d+(?:\.\d+)?)')) {
            $fields[$kv.Groups['key'].Value] = [double]::Parse($kv.Groups['val'].Value,[cultureinfo]::InvariantCulture)
        }
        if (!$fields.Contains('slot') -or $fields.slot -ne $Slot) { throw "Wrong owner in $line" }
        $timeline += [pscustomobject]$fields
    }
    return $timeline
}

function Read-AdventureEvidence($Participant,[int]$Slot) {
    $timeline = @(Read-AdventureEvents $Participant $Slot 'ADVENTURE')
    $order = if ($Slot) {
        'BEGIN CRAFT JOURNAL NIGHT DAWN FIND JOURNAL NIGHT DAWN JOURNAL SPLIT DECISION NIGHT DAWN PASS'
    } else {
        'BEGIN CRAFT FIND JOURNAL NIGHT DAWN JOURNAL NIGHT DAWN FIND JOURNAL SPLIT DECISION NIGHT DAWN PASS'
    }
    if (($timeline.event -join ' ') -ne $order) { throw "Incorrect story order in $($Participant.log)" }
    $pass = $timeline[-1]
    $expected = @{
        day=3; won=1; nights=7; dawns=7; kinds=7; modules=15; pages=15; journals=7
        finds=(@(5,2)[$Slot]); relics=7; split=1; choice=3; fortified=3; guard=2; scout=1
        recordsA=8; recordsB=2; tipsA=7; tipsB=15
    }
    foreach ($key in $expected.Keys) {
        if ($pass.$key -ne $expected[$key]) { throw "Missing or incorrect $key at slot $Slot" }
    }
    if ($pass.seed -lt 1 -or $timeline[0].seed -ne $pass.seed -or
        $timeline[1].modules -ne 15 -or $timeline[1].spent -ne 8 -or
        $pass.checks -lt 600 -or $pass.maxBytes -lt 1 -or $pass.maxBytes -gt 1100 -or
        $pass.rankA -lt 2 -or $pass.rankB -lt 2 -or $pass.core -le 0) {
        throw "Invalid victory or craft evidence at slot $Slot"
    }
    $split = $timeline | Where-Object event -eq 'SPLIT'
    $vote = $timeline | Where-Object event -eq 'DECISION'
    if ($split.share -ne 1 -or $split.demand -ne 1 -or $split.wood -ne 18 -or $vote.choice -ne 3 -or
        $vote.gates -ne 360 -or $vote.wood -ne 18 -or $vote.ballots -ne 0) { throw "Wrong vote effects at slot $Slot" }
    $previous = @{killsA=0;killsB=0;shotsA=0;shotsB=0}
    foreach ($i in 0..2) {
        $day = $i+1
        $mask = (1 -shl $day)-1
        $night = @($timeline | Where-Object event -eq 'NIGHT')[$i]
        $dawn = @($timeline | Where-Object event -eq 'DAWN')[$i]
        $book = @($timeline | Where-Object event -eq 'JOURNAL')[$i]
        if ($night.day -ne $day -or $night.seconds -ne 34+8*$day -or $night.wood -ne 6*$day -or
            $night.relics -ne $mask -or $dawn.night -ne $day -or $dawn.core -le 0 -or
            $book.day -ne $day -or $book.relics -ne $mask -or $book.entry -ne 3+$day) {
            throw "Bad day $day checkpoint at slot $Slot"
        }
        if (($i%2) -eq $Slot) {
            $find = @($timeline | Where-Object { $_.event -eq 'FIND' -and $_.day -eq $day })
            if ($find.Count -ne 1 -or $find[0].item -ne $i -or $find[0].detector -ne 1 -or $find[0].relics -ne $mask) {
                throw "Missing detector or wrong finder on day $day at slot $Slot"
            }
        }
        foreach ($key in @('killsA','killsB','shotsA','shotsB')) {
            if ($dawn.$key -le $previous[$key]) { throw "No $key progress overnight on day $day" }
            $previous[$key] = $dawn.$key
            if ($day -eq 3 -and $pass.$key -ne $dawn.$key) { throw "Victory changed $key after dawn" }
        }
    }
    return [pscustomobject]@{role=$Participant.role; processId=$Participant.process.Id; timeline=$timeline; final=$pass}
}

function Read-WaylineEvidence($Participant,[int]$Slot,$Mercy) {
    $events = @(Read-AdventureEvents $Participant $Slot 'WAYLINE')
    $order = 'HOME REQUEST CONFLICT WITHDRAW REVOTE ARRIVE WAGON ' + ('BLOCKED LIGHT JOURNAL NIGHT TRACK DAWN ' * 3) + 'PASS'
    if (($events.event -join ' ') -ne $order) { throw "Outpost story order in $($Participant.log)" }
    $preTravel = $events[0]
    $arrive = $events[5]
    $pass = $events[-1]
    if ($preTravel.seed -ne $Mercy.seed -or $preTravel.chargesA -le 16 -or $preTravel.chargesB -lt 11 -or
        $preTravel.biome -ne ([int]$preTravel.seed -band 3) -or $arrive.from -ne $preTravel.seed -or
        $arrive.seed -lt 1 -or $arrive.seed -eq $preTravel.seed -or $arrive.biome -eq $preTravel.biome -or
        $arrive.biome -ne ([int]$arrive.seed -band 3) -or $arrive.day -ne 4 -or
        $arrive.chargesA -ne 16 -or $arrive.chargesB -ne [Math]::Min(16.0,[double]$preTravel.chargesB) -or
        $arrive.rankA -ne $Mercy.rankA -or $arrive.rankB -ne $Mercy.rankB -or
        $arrive.guard -ne 2 -or $arrive.scout -ne 1 -or $arrive.choice -ne 3 -or $arrive.relics -ne 7) {
        throw "Wrong travel or inherited progress for slot $Slot"
    }
    foreach ($record in $preTravel,$arrive) {
        if ($record.marks -ne 1 -or $record.rifle -ne 1 -or $record.parts -ne 6) {
            throw "Missing earned spell mark, Saltglass or fittings at slot $Slot"
        }
    }
    if ($events[6].day -ne 4 -or $events[6].wood -ne 6 -or $events[6].choice -ne 3) {
        throw "Duplicate or missing shared wagon supplies at slot $Slot"
    }
    foreach ($i in 1..4) {
        if ($events[$i].seed -ne $preTravel.seed -or $events[$i].replay -ne @(0,1,1,1)[$i-1] -or
            $events[$i].depart -ne @(1,1,0,1)[$i-1]) { throw "Unverified travel ballot at slot $Slot" }
    }

    $previous = $null
    foreach ($i in 0..2) {
        $day = 4+$i
        $actor = @(1,0,1)[$i]
        $lane = @(2,0,1)[$i]
        $mask = @(4,5,7)[$i]
        $other = @(1,1,2)[$i]
        $used = if ($actor -eq $Slot) { $lane } else { $other }
        $ix = 7+6*$i
        $block,$light,$journal,$night,$track,$dawn = $events[$ix..($ix+5)]
        if ($block.day -ne $day -or $block.mask -ne @(0,4,5)[$i] -or $block.votes -ne 0 -or
            $light.day -ne $day -or $light.actor -ne $actor -or $light.lane -ne $lane -or
            $light.mask -ne $mask -or $light.used -ne $used -or $journal.day -ne $day -or
            $journal.entry -ne 12 -or $journal.mask -ne $mask -or $night.day -ne $day -or
            $night.mask -ne $mask -or $night.lane -ne $lane -or $night.seconds -ne @(52,55,58)[$i] -or
            $track.day -ne $day -or $track.lane -ne $lane -or
            $dawn.night -ne $day -or $dawn.core -le 0 -or $dawn.mask -ne $mask) {
            throw "Outpost relay evidence failed on day $day at slot $Slot"
        }
        foreach ($key in 'killsA','killsB','shotsA','shotsB') {
            if ($dawn.$key -lt 1 -or ($previous -and $dawn.$key -le $previous.$key)) {
                throw "No $key progress on outpost night $day at slot $Slot"
            }
            if ($day -eq 6 -and $pass.$key -ne $dawn.$key) { throw "Second victory changed $key" }
        }
        $previous = $dawn
    }
    if ($pass.seed -ne $arrive.seed -or $pass.day -ne 6 -or $pass.won -ne 1 -or $pass.nights -ne 63 -or
        $pass.dawns -ne 63 -or $pass.kinds -ne 7 -or $pass.relics -ne 7 -or $pass.choice -ne 3 -or
        $pass.mask -ne 7 -or $pass.core -ne $previous.core -or $pass.rankA -lt $arrive.rankA -or
        $pass.rankB -lt $arrive.rankB -or $pass.checks -lt 600 -or $pass.maxBytes -lt 1 -or $pass.maxBytes -gt 1100) {
        throw "Missing complete second victory for slot $Slot"
    }
    return [pscustomobject]@{role=$Participant.role; processId=$Participant.process.Id; timeline=$events; final=$pass}
}

try {
    try { $locked = $gate.WaitOne(0) } catch [Threading.AbandonedMutexException] { $locked=$true }
    if (!$locked) { throw "Another local test owns port $Port. Choose a distinct port." }
    $bound = [Net.NetworkInformation.IPGlobalProperties]::GetIPGlobalProperties().GetActiveUdpListeners()
    if ($bound.Port -contains $Port) { throw "UDP port $Port is already in use." }
    Write-Host "Adventure check in $folder on 127.0.0.1 port $Port"
    $listener = Start-AdventureParticipant 'Listen'
    Wait-AdventureMarker $listener "Created socket for bind address: 127\.0\.0\.1:$Port\b"
    Wait-AdventureMarker $listener "IpNetDriver listening on port $Port\b"
    Wait-AdventureMarker $listener 'LASTWATCH started seed [1-9]\d* story 0'
    Wait-AdventureMarker $listener 'Lastwatch party host ready'
    $guest = Start-AdventureParticipant 'Peer'
    Wait-AdventureMarker $guest "LogNet: Browse: 127\.0\.0\.1:$Port\b"
    Wait-AdventureMarker $guest 'Lastwatch party client ready'
    foreach ($day in 1..3) {
        foreach ($item in $children) { Wait-AdventureMarker $item "LASTWATCH ADVENTURE NIGHT slot=\d day=$day " }
        Write-Host "Both players reached night $day"
        foreach ($item in $children) { Wait-AdventureMarker $item "LASTWATCH ADVENTURE DAWN slot=\d night=$day " }
    }
    Wait-AdventureMarker $guest 'LASTWATCH ADVENTURE PASS slot=1 '
    Wait-AdventureMarker $listener 'LASTWATCH ADVENTURE PASS slot=0 '
    if ($ContinueWatch) {
        foreach ($item in $children) { Wait-AdventureMarker $item 'LASTWATCH WAYLINE ARRIVE ' }
        Write-Host 'Both players continued to the second outpost'
        foreach ($day in 4..6) {
            foreach ($item in $children) { Wait-AdventureMarker $item "LASTWATCH WAYLINE NIGHT slot=\d day=$day " }
            Write-Host "Both players read the broadcast and reached night $day"
            foreach ($item in $children) { Wait-AdventureMarker $item "LASTWATCH WAYLINE DAWN slot=\d night=$day " }
        }
        Wait-AdventureMarker $guest 'LASTWATCH WAYLINE PASS slot=1 '
        Wait-AdventureMarker $listener 'LASTWATCH WAYLINE PASS slot=0 '
    }
    foreach ($item in $children) {
        $remaining = [int][Math]::Max(0.0,($deadline-[DateTime]::UtcNow).TotalMilliseconds)
        if (!$item.process.WaitForExit([Math]::Min(45000,$remaining)) -or $item.process.ExitCode -ne 0) {
            throw "$($item.role) did not exit cleanly."
        }
    }
    Update-AdventureLogs
    $server = Read-AdventureEvidence $listener 0
    $client = Read-AdventureEvidence $guest 1
    foreach ($key in 'seed','shotsA','shotsB','killsA','killsB','rankA','rankB','core','relics','choice') {
        if ($server.final.$key -ne $client.final.$key) { throw "Final $key diverged." }
    }
    $evidence = [ordered]@{
        result='PASS'; mode=$mode; started=$start.ToString('o'); completed=[DateTime]::UtcNow.ToString('o')
        address='127.0.0.1'; port=$Port; transport='Unreal IP loopback'; steam=$false
        secondsPerNight=@(42,50,58); participants=@($server,$client)
        checks=@('personal Slate crafting and pages','repeat dialogue without extra gift','detector at three relics',
            'distinct discoverers','two private journals','three harvests','camp rumor','companion training',
            'two defenders on every night','split vote','unanimous fortifications','matching victory snapshots')
    }
    if ($ContinueWatch) {
        $outpostA = Read-WaylineEvidence $listener 0 $server.final
        $outpostB = Read-WaylineEvidence $guest 1 $client.final
        foreach ($i in 0..($outpostA.timeline.Count-1)) {
            $a = $outpostA.timeline[$i]
            $b = $outpostB.timeline[$i]
            foreach ($key in $a.PSObject.Properties.Name) {
                if ($key -notin 'utc','slot','used','checks','maxBytes' -and $a.$key -ne $b.$key) {
                    throw "Outpost $($a.event) diverged on $key."
                }
            }
        }
        $evidence.secondsPerNight += @(52,55,58)
        $evidence.outpost = @($outpostA,$outpostB)
        $evidence.checks += @('conflicting replay and departure votes','withdrawal and unanimous departure',
            'new climate and seed','trained spell and fitted Saltglass carried forward','travel charge cap',
            'single wagon reward','early dusk blocked each day','one relay per dawn','first enemy tracks chosen gate',
            'ordered broadcasts and journals','both defend all six nights',
            'matching second victory snapshots')
    }
    $evidence | ConvertTo-Json -Depth 6 | Set-Content -LiteralPath (Join-Path $folder 'evidence.json') -Encoding utf8
    if ($ContinueWatch) {
        Write-Output "PASS  seeds $($server.final.seed) and $($outpostA.final.seed), six nights, three relays, final beacon $($outpostA.final.core)."
        return
    }
    Write-Output "PASS  seed $($server.final.seed), three nights, 3 relics, $($server.final.killsA + $server.final.killsB) kills, $($server.final.core) beacon health."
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
