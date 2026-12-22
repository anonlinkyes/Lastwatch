#requires -Version 7.0
# Real-time two-controller run, using an existing Development build. Only the
# listener owns the simulation. This script observes logs and never drives UE
# via the desktop, a console connection, saved games or debug commands.
[CmdletBinding()]
param(
    [ValidateRange(10000,29999)][int]$Port = 18879,
    [ValidateRange(100,600)][int]$TimeoutSeconds = 210,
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
$folder = Join-Path $root ('Saved\Checks\YardNet-' + $start.ToString('yyyyMMdd-HHmmss-fff'))
New-Item -ItemType Directory -Path $folder | Out-Null
$children = [Collections.Generic.List[object]]::new()
$gate = [Threading.Mutex]::new($false,"Local\LastwatchLoopback_$Port")
$locked = $false
$failure = 'LASTWATCH YARDNET FAIL|LASTWATCH started seed 0\b|Lastwatch joined slot [2-9]|Lastwatch rejected an incomplete world update|Lastwatch could not encode a valid snapshot|Fatal error:|Assertion failed:|Ensure condition failed:'
$signals = "$failure|LASTWATCH YARDNET|LASTWATCH YARD STUDY|Lastwatch party (host|client) ready|LASTWATCH started seed|IpNetDriver listening|Created socket for bind address|LogNet: Browse: 127\."

function Start-YardParticipant([string]$Role) {
    $base = Join-Path $folder $Role
    $work = Join-Path $base 'Work'
    $userDir = Join-Path $base 'Profile'
    New-Item -Path $work,$userDir -ItemType Directory -Force | Out-Null
    $log = Join-Path $base 'engine.log'
    $flags = $prefix + @('-WatchRoomProbe','-WatchSeededNet','-WatchYardNet',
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

function Update-YardLogs {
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

function Wait-YardMarker($Participant,[string]$Pattern) {
    do {
        Update-YardLogs
        if ($Participant.events -match $Pattern) { return }
        if ($Participant.process.HasExited) { break }
        foreach ($item in $children) {
            if ($item.process.HasExited -and $item.events -notmatch 'LASTWATCH YARDNET PASS ') {
                throw "Premature exit in $($item.role). See $($item.log)"
            }
        }
        Start-Sleep -Milliseconds 650
    } while ([DateTime]::UtcNow -lt $deadline)
    throw "Missing '$Pattern' in $($Participant.log)"
}

function Read-YardEvidence($Participant,[int]$Slot) {
    $lines = @($Participant.events -split '\r?\n' | Where-Object { $_ -match 'LASTWATCH YARDNET ' })
    $timeline = @()
    foreach ($line in $lines) {
        $entry = [regex]::Match($line,'^\[(?<utc>\d{4}\.\d\d\.\d\d-\d\d\.\d\d\.\d\d:\d{3})\].*LASTWATCH YARDNET (?<event>[A-Z]+) (?<detail>.+)$')
        if (!$entry.Success) { throw "Invalid UTC marker in $($Participant.log)" }
        $fields = [ordered]@{ utc=$entry.Groups['utc'].Value; event=$entry.Groups['event'].Value }
        foreach ($kv in [regex]::Matches($entry.Groups['detail'].Value,'(?<key>\w+)=(?<val>-?\d+(?:\.\d+)?)')) {
            $key = $kv.Groups['key'].Value
            if ($fields.Contains($key)) { throw "Duplicate $key in $line" }
            $fields[$key] = [double]::Parse($kv.Groups['val'].Value,[cultureinfo]::InvariantCulture)
        }
        if (!$fields.Contains('slot') -or $fields.slot -ne $Slot) { throw "Wrong owner in $line" }
        $timeline += [pscustomobject]$fields
    }
    $sequence = 'BEGIN APPROACH LINE BIND BODY HEAD SHOULDER LEG SPARK DUSK DAWN CARRY DRAW CLOSE BLADE PAIR RESET PASS'
    if (($timeline.event -join ' ') -ne $sequence) { throw "Incomplete observation sequence in $($Participant.log)" }
    $at = @{}
    foreach ($entry in $timeline) { $at[$entry.event] = $entry }
    # Both observers must see the guest wound a second skeleton, then the
    # host finish it. Only kill XP may have arrived at either of those times.
    $defense = @($Participant.events -split '\r?\n' | Where-Object {
        $_ -match 'LASTWATCH YARD(NET (DUSK|DAWN)| STUDY (TAG|FINISH)) slot='
    })
    if ($defense.Count -ne 4 -or $defense[0] -notmatch 'YARDNET DUSK ' -or
        $defense[1] -notmatch "STUDY TAG slot=$Slot hp=32\.0 killsA=0 killsB=1 xpA=0 xpB=1\b" -or
        $defense[2] -notmatch "STUDY FINISH slot=$Slot killsA=1 killsB=1 xpA=1 xpB=1\b" -or
        $defense[3] -notmatch 'YARDNET DAWN ') {
        throw "Expected frost at 32 HP and XP 0/1 then 1/1 before dawn. Observed $($defense -join ' | ')"
    }
    $seed = $at.BEGIN.seed
    if ($seed -lt 1 -or $at.PASS.seed -ne $seed -or $at.BEGIN.host -ne (1-$Slot) -or
        $at.BEGIN.peers -ne 2 -or $at.BEGIN.loopback -ne 1 -or $at.PASS.day -ne 2 -or
        $at.PASS.checks -lt 320 -or $at.PASS.maxBytes -lt 1 -or $at.PASS.maxBytes -gt 1100 -or
        $at.PASS.killsA -lt 1 -or $at.PASS.held -ne 2 -or $at.PASS.frost -ne 3 -or
        $at.PASS.a -ne 0 -or $at.PASS.b -ne 0) {
        throw "Final state incomplete at $($Participant.log)"
    }
    $actions = @{BIND=1; BODY=0; HEAD=1; SHOULDER=0; LEG=1; SPARK=1; CARRY=1; DRAW=1; BLADE=1; PAIR=0}
    foreach ($name in $actions.Keys) {
        if ($at[$name].sent -ne [int]($Slot -eq $actions[$name])) { throw "Wrong shooter at $name." }
    }
    # Direct damage recorded as tenths. Zone identity must agree as well as
    # damage, especially where a torso and a leg read the same number.
    $targets = @{
        BODY=@(320,0); HEAD=@(320,480); SHOULDER=@(640,480); LEG=@(640,320)
        SPARK=@(640,400); DUSK=@(0,0); DAWN=@(0,0); CARRY=@(0,640)
        BLADE=@(0,760); PAIR=@(480,760); RESET=@(0,0)
    }
    foreach ($name in $targets.Keys) {
        if ($at[$name].a -ne $targets[$name][0] -or $at[$name].b -ne $targets[$name][1]) {
            throw "Incorrect coat value at $name."
        }
    }
    $zones = @($at.BODY.zoneA,$at.HEAD.zoneB,$at.SHOULDER.zoneA,$at.LEG.zoneB,$at.SPARK.zoneB,$at.BLADE.zoneB)
    if (($zones | Sort-Object -Unique).Count -ne 6 -or ($zones | Measure-Object -Minimum).Minimum -lt 1 -or
        $at.HEAD.zoneB -ne $at.PAIR.zoneA -or $at.CARRY.zoneB -ne $at.SHOULDER.zoneA) {
        throw 'Readout zones do not distinguish body, head, shoulder, leg, spell and axe.'
    }
    foreach ($row in $timeline[1..($timeline.Count-2)]) {
        $night = $row.event -in 'DUSK','RESET'
        $expectedA = if ($row.day -eq 1) { 0 } else { $at.DAWN.killsA }
        $expectedB = if ($row.day -eq 1) { 0 } else { 2 }
        if ($row.xpA -ne $expectedA -or $row.xpB -ne $expectedB) {
            throw "At $($row.event) expected XP $expectedA/$expectedB, observed $($row.xpA)/$($row.xpB) for kills $($row.killsA)/$($row.killsB)."
        }
        if ($row.night -ne [int]$night -or
            $row.marksA -ne 0 -or $row.gearA -ne 0) { throw "Unexpected host or time at $($row.event)." }
        if ($row.day -eq 1) {
            if ($row.held -ne -1 -or $row.marksB -ne 0 -or $row.killsA -ne 0 -or $row.killsB -ne 0) {
                throw 'The yard granted progress without combat.'
            }
        } elseif ($row.day -ne 2 -or $row.frost -ne 3 -or $row.marksB -ne 48 -or $row.held -ne 2 -or
            $row.killsA -lt 1 -or $row.killsA -ne $at.DAWN.killsA -or $row.killsB -ne 1 -or
            $row.xpA -ne $at.DAWN.xpA -or $row.xpB -ne $at.DAWN.xpB) {
            throw 'A real frost charge was missing, spent on a dummy, or experience changed after dawn.'
        }
    }
    if ($at.PASS.xpA -ne $at.DAWN.killsA -or $at.PASS.xpB -ne 2 -or
        $at.PASS.killsA -ne $at.DAWN.killsA -or $at.PASS.killsB -ne 1) {
        throw "At second dusk expected XP $($at.DAWN.killsA)/2, observed $($at.PASS.xpA)/$($at.PASS.xpB) for kills $($at.PASS.killsA)/$($at.PASS.killsB)."
    }
    if ($at.BODY.shotsA -ne 1 -or $at.BODY.shotsB -ne 0 -or
        $at.LEG.shotsA -ne 2 -or $at.LEG.shotsB -ne 2 -or $at.LEG.hitsB -ne 1 -or
        $at.LEG.ammoA -ne 10 -or $at.LEG.ammoB -ne 10 -or $at.SPARK.casts -ne 1 -or
        $at.SPARK.hit -ne 0 -or $at.SPARK.school -ne 1 -or $at.DAWN.casts -lt 4 -or
        $at.DAWN.school -ne 2 -or $at.DAWN.shotsB -ne 2 -or $at.DAWN.age-$at.DUSK.age -lt 40 -or
        $at.DAWN.age-$at.DUSK.age -gt 43 -or $at.CARRY.ammoB -ne 11 -or
        $at.PAIR.shotsA -ne $at.DAWN.shotsA+1 -or $at.PAIR.shotsB -ne 4 -or
        $at.PAIR.hitsA -ne 1 -or $at.PAIR.hitsB -ne 1 -or $at.PAIR.gearB -ne 12 -or
        [Math]::Abs($at.BLADE.yB+9.80) -gt .3 -or [Math]::Abs($at.HEAD.yB+2.45) -gt .3) {
        throw 'Live shots, casting, weapon change, physical range or the defense was not verified.'
    }
    return [pscustomobject]@{role=$Participant.role; processId=$Participant.process.Id; timeline=$timeline; final=$at.PASS}
}

try {
    try { $locked = $gate.WaitOne(0) } catch [Threading.AbandonedMutexException] { $locked=$true }
    if (!$locked) { throw "Another local test owns port $Port. Choose a distinct port." }
    $bound = [Net.NetworkInformation.IPGlobalProperties]::GetIPGlobalProperties().GetActiveUdpListeners()
    if ($bound.Port -contains $Port) { throw "UDP port $Port is already in use." }
    Write-Host "Yard check in $folder on 127.0.0.1 port $Port"
    $listener = Start-YardParticipant 'Listen'
    Wait-YardMarker $listener "Created socket for bind address: 127\.0\.0\.1:$Port\b"
    Wait-YardMarker $listener "IpNetDriver listening on port $Port\b"
    Wait-YardMarker $listener 'LASTWATCH YARD STUDY listening for loopback client'
    Wait-YardMarker $listener 'LASTWATCH started seed [1-9]\d* story 0 roster 1\b'
    Wait-YardMarker $listener 'Lastwatch party host ready'
    $guest = Start-YardParticipant 'Peer'
    Wait-YardMarker $guest "LogNet: Browse: 127\.0\.0\.1:$Port\b"
    Wait-YardMarker $guest 'Lastwatch party client ready\. Assigned slot 1\.'
    foreach ($stage in 'BEGIN','BODY','HEAD','SHOULDER','LEG','SPARK','DUSK','DAWN','CARRY','BLADE','PAIR','RESET') {
        foreach ($item in $children) { Wait-YardMarker $item "LASTWATCH YARDNET $stage slot=\d " }
    }
    Wait-YardMarker $guest 'LASTWATCH YARDNET PASS slot=1 '
    Wait-YardMarker $listener 'LASTWATCH YARDNET PASS slot=0 '
    foreach ($item in $children) {
        $remaining = [int][Math]::Max(0.0,($deadline-[DateTime]::UtcNow).TotalMilliseconds)
        if (!$item.process.WaitForExit([Math]::Min(45000,$remaining)) -or $item.process.ExitCode -ne 0) {
            throw "$($item.role) did not exit cleanly."
        }
    }
    Update-YardLogs
    $server = Read-YardEvidence $listener 0
    $client = Read-YardEvidence $guest 1
    if ($server.final.seed -ne $client.final.seed -or $server.processId -eq $client.processId -or
        $listener.events -notmatch "LASTWATCH started seed $($server.final.seed) story 0 roster 1\b") {
        throw 'Both sides must run in the same hosted valley as separate processes.'
    }
    foreach ($i in 1..($server.timeline.Count-2)) {
        foreach ($key in 'day','night','a','b','zoneA','zoneB','gearA','gearB','hitsA','hitsB','ammoA','ammoB','shotsA','shotsB','xpA','xpB','killsA','killsB','casts','hit','school','frost','held','marksA','marksB') {
            if ($null -eq $server.timeline[$i].$key -or $server.timeline[$i].$key -ne $client.timeline[$i].$key) {
                throw "Divergent $key at $($server.timeline[$i].event)."
            }
        }
    }
    foreach ($key in 'shotsA','shotsB','killsA','killsB','xpA','xpB','frost','held') {
        if ($server.final.$key -ne $client.final.$key) { throw "Final $key diverged between peers." }
    }
    $evidence = [ordered]@{
        result='PASS'; mode=$mode; started=$start.ToString('o'); completed=[DateTime]::UtcNow.ToString('o')
        address='127.0.0.1'; port=$Port; transport='Unreal IP loopback'; steam=$false
        seed=$server.final.seed; participants=@($server,$client)
        checks=@('live host and client controls','independent body, head, shoulder and leg readouts',
            'coal spark cost and damage without combat rewards','first dusk clears both readouts',
            'actual frost practice in a full night defense','guest frost assist pays once at dawn',
            'dawn charge survives rifle and axe contacts without awarding XP',
            'melee and firearm readouts coexist','second dusk clears marks on coat, retains trained effect')
    }
    $evidence | ConvertTo-Json -Depth 6 | Set-Content -LiteralPath (Join-Path $folder 'evidence.json') -Encoding utf8
    Write-Output "PASS  Independent yard impacts, one full night of combat and a retained frost charge. Evidence in $folder"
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
