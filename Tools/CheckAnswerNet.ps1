#requires -Version 7.0
# Real-time two-controller run, using an existing Development build. Only the
# listener owns the simulation. This script observes logs and never drives UE
# via the desktop, a console connection, saved games or debug commands.
[CmdletBinding()]
param(
    [ValidateSet(18883)][int]$Port = 18883,
    [ValidateRange(120,600)][int]$TimeoutSeconds = 230,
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
$folder = Join-Path $root ('Saved\Checks\AnswerNet-' + $start.ToString('yyyyMMdd-HHmmss-fff'))
New-Item -ItemType Directory -Path $folder | Out-Null
$children = [Collections.Generic.List[object]]::new()
$gate = [Threading.Mutex]::new($false,"Local\LastwatchLoopback_$Port")
$locked = $false
$failure = 'LASTWATCH ANSWERNET FAIL|LASTWATCH started seed 0\b|Lastwatch joined slot [2-9]|Lastwatch rejected an incomplete world update|Lastwatch could not encode a valid snapshot|Fatal error:|Assertion failed:|Ensure condition failed:'
$signals = "$failure|LASTWATCH ANSWERNET|LASTWATCH ANSWER STUDY|Lastwatch party (host|client) ready|LASTWATCH started seed|IpNetDriver listening|Created socket for bind address|LogNet: Browse: 127\."

function Start-AnswerParticipant([string]$Role) {
    $base = Join-Path $folder $Role
    $work = Join-Path $base 'Work'
    $userDir = Join-Path $base 'Profile'
    New-Item -Path $work,$userDir -ItemType Directory -Force | Out-Null
    $log = Join-Path $base 'engine.log'
    $flags = $prefix + @('-WatchRoomProbe','-WatchSeededNet','-WatchAnswerNet',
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

function Update-AnswerLogs {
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

function Wait-AnswerMarker($Participant,[string]$Pattern) {
    do {
        Update-AnswerLogs
        if ($Participant.events -match $Pattern) { return }
        if ($Participant.process.HasExited) { break }
        foreach ($item in $children) {
            if ($item.process.HasExited -and $item.events -notmatch 'LASTWATCH ANSWERNET PASS ') {
                throw "Premature exit in $($item.role). See $($item.log)"
            }
        }
        Start-Sleep -Milliseconds 650
    } while ([DateTime]::UtcNow -lt $deadline)
    throw "Missing '$Pattern' in $($Participant.log)"
}

function Read-AnswerEvidence($Participant,[int]$Slot) {
    $lines = @($Participant.events -split '\r?\n' | Where-Object { $_ -match 'LASTWATCH ANSWERNET ' })
    $timeline = @()
    foreach ($line in $lines) {
        $entry = [regex]::Match($line,'^\[(?<utc>\d{4}\.\d\d\.\d\d-\d\d\.\d\d\.\d\d:\d{3})\].*LASTWATCH ANSWERNET (?<event>[A-Z]+) (?<detail>.+)$')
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
    $sequence = 'BEGIN MIRA BOOK REGULATOR LOCKED POSITIONS BLOOD DUSK DAWN BUILT DENIED WOUND SECOND PRIMED OUTSIDE INSIDE HEALED PASS'
    if (($timeline.event -join ' ') -ne $sequence) { throw "Incomplete observation sequence in $($Participant.log)" }
    $at = @{}
    foreach ($entry in $timeline) { $at[$entry.event] = $entry }
    if ($at.BEGIN.seed -ne 1048 -or $at.BEGIN.port -ne $Port -or $at.PASS.seed -ne $at.BEGIN.seed -or
        $at.BEGIN.host -ne (1-$Slot) -or $at.BEGIN.peers -ne 2 -or $at.BEGIN.loopback -ne 1 -or
        $at.PASS.day -ne 2 -or $at.PASS.checks -lt 325 -or $at.PASS.maxBytes -lt 1 -or $at.PASS.maxBytes -gt 1100) {
        throw "Wrong room, keeper or snapshot count at $($Participant.log)"
    }
    # Match each reliable action and trigger with the keeper who sent it.
    $actions = @{MIRA=1; BOOK=0; REGULATOR=0; LOCKED=1; BUILT=1; DENIED=0; WOUND=0; PRIMED=1; OUTSIDE=1; HEALED=1}
    foreach ($event in $actions.Keys) {
        if ($at[$event].sent -ne [int]($actions[$event] -eq $Slot)) { throw "Wrong participant sent $event" }
    }
    foreach ($entry in $timeline[1..($timeline.Count-2)]) {
        if ($entry.coilH -ne 0 -or $entry.rifleH -ne 0 -or $entry.hpG -ne 100) {
            throw "Progress or health crossed roles at $($entry.event)."
        }
    }
    if ($at.MIRA.charges -ne 8 -or $at.BOOK.relics -ne 1 -or $at.REGULATOR.relics -ne 3 -or
        $at.LOCKED.rankG -ne 1 -or $at.LOCKED.rifleG -ne 0 -or $at.LOCKED.charges -ne 8 -or
        $at.DUSK.night -ne 1 -or $at.DAWN.night -ne 0 -or ($at.DAWN.age - $at.DUSK.age) -lt 41 -or
        $at.DAWN.rankG -lt 2 -or $at.DAWN.kills -lt 5 -or $at.DAWN.blood -ne 3 -or $at.DAWN.arc -ne 3 -or
        $at.DAWN.castsG -lt 6 -or $at.DAWN.coilG -ne 0 -or $at.DAWN.charges -ne 8 -or
        $at.BUILT.charges -ne 2 -or $at.BUILT.ammo -ne 9 -or $at.BUILT.noteG -ne 128) {
        throw 'Shared regulator, personal practice, rank or full-price rifle purchase was missing.'
    }
    foreach ($event in 'BUILT','DENIED','WOUND','SECOND','PRIMED','OUTSIDE','INSIDE','HEALED') {
        if ($at[$event].coilG -ne 1 -or $at[$event].rifleG -ne 1) { throw "Guest lost the coil at $event." }
    }
    if ($at.WOUND.hpH -ne 94 -or $at.WOUND.castsH -ne 1 -or $at.SECOND.night -ne 1 -or
        $at.PRIMED.castsG -ne $at.SECOND.castsG+1 -or $at.PRIMED.ready -ne 3 -or
        $at.OUTSIDE.gap -le 5 -or $at.OUTSIDE.hpH -ne 94 -or $at.OUTSIDE.crit -ne 1 -or
        $at.OUTSIDE.ready -ne 3 -or $at.OUTSIDE.element -ne 3 -or $at.OUTSIDE.ammo -ne 8 -or
        $at.INSIDE.gap -ge 5 -or $at.INSIDE.hpH -ne 94 -or $at.INSIDE.ready -ne 3 -or
        $at.HEALED.hpH -ne 100 -or $at.HEALED.gap -ge 5 -or $at.HEALED.crit -ne 1 -or
        $at.HEALED.element -ne 3 -or $at.HEALED.ready -ne -1 -or $at.HEALED.ammo -ne 7 -or
        $at.HEALED.shots -ne $at.SECOND.shots+2 -or $at.HEALED.castsG -ne $at.PRIMED.castsG -or
        $at.HEALED.noteH -ne 130 -or $at.HEALED.noteG -ne 129 -or
        $at.PASS.sent -ne 129 -or $at.PASS.received -ne 130 -or $at.PASS.hp -ne 100 -or $at.PASS.shots -ne 2) {
        throw 'The two shots did not preserve and then spend the same charge for the wounded host.'
    }
    return [pscustomobject]@{role=$Participant.role; processId=$Participant.process.Id; timeline=$timeline; final=$at.PASS}
}

try {
    try { $locked = $gate.WaitOne(0) } catch [Threading.AbandonedMutexException] { $locked=$true }
    if (!$locked) { throw "Another local test owns port $Port." }
    $bound = [Net.NetworkInformation.IPGlobalProperties]::GetIPGlobalProperties().GetActiveUdpListeners()
    if ($bound.Port -contains $Port) { throw "UDP port $Port is already in use." }
    Write-Host "Answer check in $folder on 127.0.0.1 port $Port"
    $listener = Start-AnswerParticipant 'Listen'
    Wait-AnswerMarker $listener "Created socket for bind address: 127\.0\.0\.1:$Port\b"
    Wait-AnswerMarker $listener "IpNetDriver listening on port $Port\b"
    Wait-AnswerMarker $listener 'LASTWATCH ANSWER STUDY listening for loopback client'
    Wait-AnswerMarker $listener 'LASTWATCH started seed [1-9]\d* story 0 roster 1\b'
    Wait-AnswerMarker $listener 'Lastwatch party host ready'
    $guest = Start-AnswerParticipant 'Peer'
    Wait-AnswerMarker $guest "LogNet: Browse: 127\.0\.0\.1:$Port\b"
    Wait-AnswerMarker $guest 'Lastwatch party client ready\. Assigned slot 1\.'
    foreach ($stage in 'BEGIN','REGULATOR','LOCKED','DUSK','DAWN','BUILT','DENIED','WOUND','SECOND','PRIMED','OUTSIDE','INSIDE','HEALED') {
        foreach ($item in $children) { Wait-AnswerMarker $item "LASTWATCH ANSWERNET $stage slot=\d " }
    }
    Wait-AnswerMarker $guest 'LASTWATCH ANSWERNET PASS slot=1 '
    Wait-AnswerMarker $listener 'LASTWATCH ANSWERNET PASS slot=0 '
    foreach ($item in $children) {
        $remaining = [int][Math]::Max(0.0,($deadline-[DateTime]::UtcNow).TotalMilliseconds)
        if (!$item.process.WaitForExit([Math]::Min(45000,$remaining)) -or $item.process.ExitCode -ne 0) {
            throw "$($item.role) did not exit cleanly."
        }
    }
    Update-AnswerLogs
    $server = Read-AnswerEvidence $listener 0
    $client = Read-AnswerEvidence $guest 1
    if ($server.final.seed -ne $client.final.seed -or $server.processId -eq $client.processId -or
        $listener.events -notmatch "LASTWATCH started seed $($server.final.seed) story 0 roster 1\b") {
        throw 'Both sides must run in the same hosted valley as separate processes.'
    }
    foreach ($i in 1..($server.timeline.Count-2)) {
        foreach ($key in 'day','night','relics','hpH','hpG','rifleH','rifleG','coilH','coilG','rankG','blood','arc','ready','castsH','castsG','ammo','charges','shots','kills','element','crit','noteH','noteG') {
            if ($null -eq $server.timeline[$i].$key -or $server.timeline[$i].$key -ne $client.timeline[$i].$key) {
                throw "Divergent $key at $($server.timeline[$i].event)."
            }
        }
    }
    $evidence = [ordered]@{
        result='PASS'; mode=$mode; started=$start.ToString('o'); completed=[DateTime]::UtcNow.ToString('o')
        address='127.0.0.1'; port=$Port; transport='Unreal IP loopback'; steam=$false
        seed=$server.final.seed; participants=@($server,$client)
        checks=@('host collects shared regulator','guest cannot fit before rank two',
            'first night earns both memories','guest spends six charges','host cannot copy fitting',
            'real blood cost on host','primed lightning shot outside five metres',
            'same primed effect reaches host in range','separate sender and recipient notices')
    }
    $evidence | ConvertTo-Json -Depth 6 | Set-Content -LiteralPath (Join-Path $folder 'evidence.json') -Encoding utf8
    Write-Output "PASS  Guest earned Ruth's Answer. One out-of-range shot, then six HP restored to the host. Evidence in $folder"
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
