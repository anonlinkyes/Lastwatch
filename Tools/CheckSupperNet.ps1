#requires -Version 7.0
# Real-time two-controller run, using an existing Development build. Only the
# listener owns the simulation. This script observes logs and never drives UE
# via the desktop, a console connection, saved games or debug commands.
[CmdletBinding()]
param(
    [ValidateSet(18885)][int]$Port = 18885,
    [ValidateRange(120,600)][int]$TimeoutSeconds = 200,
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
$folder = Join-Path $root ('Saved\Checks\SupperNet-' + $start.ToString('yyyyMMdd-HHmmss-fff'))
New-Item -ItemType Directory -Path $folder | Out-Null
$children = [Collections.Generic.List[object]]::new()
$gate = [Threading.Mutex]::new($false,"Local\LastwatchLoopback_$Port")
$locked = $false
$failure = 'LASTWATCH SUPPERNET FAIL|LASTWATCH started seed 0\b|Lastwatch joined slot [2-9]|Lastwatch rejected an incomplete world update|Lastwatch could not encode a valid snapshot|Fatal error:|Assertion failed:|Ensure condition failed:'
$signals = "$failure|LASTWATCH SUPPERNET|LASTWATCH SUPPER STUDY|Lastwatch party (host|client) ready|LASTWATCH started seed|IpNetDriver listening|Created socket for bind address|LogNet: Browse: 127\."

function Start-SupperParticipant([string]$Role) {
    $base = Join-Path $folder $Role
    $work = Join-Path $base 'Work'
    $userDir = Join-Path $base 'Profile'
    New-Item -Path $work,$userDir -ItemType Directory -Force | Out-Null
    $log = Join-Path $base 'engine.log'
    $flags = $prefix + @('-WatchRoomProbe','-WatchSeededNet','-WatchSupperNet',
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

function Update-SupperLogs {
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

function Wait-SupperMarker($Participant,[string]$Pattern) {
    do {
        Update-SupperLogs
        if ($Participant.events -match $Pattern) { return }
        if ($Participant.process.HasExited) { break }
        foreach ($item in $children) {
            if ($item.process.HasExited -and $item.events -notmatch 'LASTWATCH SUPPERNET PASS ') {
                throw "Premature exit in $($item.role). See $($item.log)"
            }
        }
        Start-Sleep -Milliseconds 650
    } while ([DateTime]::UtcNow -lt $deadline)
    throw "Missing '$Pattern' in $($Participant.log)"
}

function Read-SupperEvidence($Participant,[int]$Slot) {
    $lines = @($Participant.events -split '\r?\n' | Where-Object { $_ -match 'LASTWATCH SUPPERNET ' })
    $timeline = @()
    foreach ($line in $lines) {
        $entry = [regex]::Match($line,'^\[(?<utc>\d{4}\.\d\d\.\d\d-\d\d\.\d\d\.\d\d:\d{3})\].*LASTWATCH SUPPERNET (?<event>[A-Z]+) (?<detail>.+)$')
        if (!$entry.Success) { throw "Invalid UTC marker in $($Participant.log)" }
        $fields = [ordered]@{ utc=$entry.Groups['utc'].Value; event=$entry.Groups['event'].Value }
        foreach ($kv in [regex]::Matches($entry.Groups['detail'].Value,'(?<key>\w+)=(?<val>-?\d+(?:\.\d+)?)')) {
            $key = $kv.Groups['key'].Value
            if ($fields.Contains($key)) { throw "Duplicate $key in $line" }
            $fields[$key] = [double]::Parse($kv.Groups['val'].Value,[cultureinfo]::InvariantCulture)
        }
        if (!$fields.Contains('slot') -or $fields.slot -ne $Slot) { throw "Wrong participant in $line" }
        $timeline += [pscustomobject]$fields
    }
    $expected = 'BEGIN ASK CHAIR RADIO REPLY PARK RIME SPEND WARD NIGHT FAR NEAR HELPED AGAIN EMPTY PASS'
    if (($timeline.event -join ' ') -ne $expected) { throw "Incomplete handoff on slot $Slot" }
    $at = @{}
    foreach ($entry in $timeline) { $at[$entry.event]=$entry }
    if ($at.BEGIN.host -ne (1-$Slot) -or $at.BEGIN.peers -ne 2 -or $at.BEGIN.loopback -ne 1 -or
        $at.BEGIN.port -ne $Port -or $at.BEGIN.seed -ne 1048 -or $at.PASS.seed -ne $at.BEGIN.seed -or
        $at.PASS.checks -lt 85 -or $at.PASS.maxBytes -gt 1100) {
        throw "Unexpected test room or snapshot count for slot $Slot."
    }
    $actions = @{ASK=1; CHAIR=1; RADIO=1; REPLY=1; RIME=0; SPEND=0; WARD=0; FAR=0; HELPED=0; AGAIN=0; EMPTY=0}
    foreach ($event in $actions.Keys) {
        if ($at[$event].sent -ne [int]($actions[$event] -eq $Slot)) { throw "Wrong participant sent $event" }
    }
    foreach ($entry in $timeline[1..($timeline.Count-2)]) {
        if ($entry.songH -or $entry.memH -or $entry.castsG -or $entry.lightG -ne 100 -or $entry.day -ne 1) {
            throw "Personal memories, spell casts or light crossed roles at $($entry.event)."
        }
    }
    if ($at.ASK.noteG -ne 135 -or $at.ASK.songG -ne 1 -or $at.ASK.memG -or
        $at.CHAIR.memG -ne 1 -or $at.RADIO.memG -ne 9 -or $at.RADIO.songG -ne 1 -or
        $at.REPLY.songG -ne 2 -or $at.REPLY.noteG -ne 136 -or $at.REPLY.memG -ne 9) {
        throw 'The guest must hear the question, visit both clues, and return for the verse.'
    }
    if ($at.PARK.gap -le 5 -or $at.RIME.spellH -ne 2 -or $at.SPEND.castsH -ne 6 -or
        $at.SPEND.night -or $at.WARD.spellH -or $at.NIGHT.night -ne 1 -or !$at.NIGHT.sent -or
        $at.FAR.songG -ne 2 -or $at.FAR.castsH -ne 6 -or $at.FAR.ward -or $at.FAR.gap -le 4 -or
        $at.FAR.lightH -lt 18 -or $at.FAR.lightH -ge 30 -or $at.NEAR.gap -gt 4 -or $at.NEAR.castsH -ne 6 -or
        $at.NEAR.lightH -ge 30 -or $at.NEAR.songG -ne 2) {
        throw 'The host must lack light for the same ward both outside and inside the four metre radius.'
    }
    if ($at.HELPED.castsH -ne 7 -or $at.HELPED.ward -ne 1 -or $at.HELPED.spellH -ne 0 -or
        $at.HELPED.songG -ne 3 -or $at.HELPED.gap -gt 4 -or $at.HELPED.lightH -gt 2 -or
        $at.HELPED.noteH -ne 139 -or $at.HELPED.noteG -ne 138 -or $at.AGAIN.spellH -ne 2 -or
        $at.EMPTY.castsH -ne 7 -or $at.EMPTY.gap -gt 4 -or $at.EMPTY.songG -ne 3 -or $at.EMPTY.ward -or
        $at.EMPTY.noteH -ne $at.FAR.noteH -or $at.EMPTY.lightH -lt 5 -or $at.EMPTY.lightH -ge 17 -or
        $at.PASS.hostCasts -ne 7 -or $at.PASS.giver -ne 3 -or $at.PASS.guestLight -ne 100) {
        throw 'The verse must cover exactly one successful ward with two distinct receipts.'
    }
    return [pscustomobject]@{role=$Participant.role; processId=$Participant.process.Id; timeline=$timeline; final=$at.PASS}
}

try {
    try { $locked = $gate.WaitOne(0) } catch [Threading.AbandonedMutexException] { $locked=$true }
    if (!$locked) { throw "Another local test owns port $Port." }
    $bound = [Net.NetworkInformation.IPGlobalProperties]::GetIPGlobalProperties().GetActiveUdpListeners()
    if ($bound.Port -contains $Port) { throw "UDP port $Port is already in use." }
    Write-Host "Supper check in $folder on 127.0.0.1 port $Port"
    $listener = Start-SupperParticipant 'Listen'
    Wait-SupperMarker $listener "Created socket for bind address: 127\.0\.0\.1:$Port\b"
    Wait-SupperMarker $listener "IpNetDriver listening on port $Port\b"
    Wait-SupperMarker $listener 'LASTWATCH SUPPER STUDY listening for loopback client'
    Wait-SupperMarker $listener 'LASTWATCH started seed [1-9]\d* story 0 roster 1\b'
    Wait-SupperMarker $listener 'Lastwatch party host ready'
    $guest = Start-SupperParticipant 'Peer'
    Wait-SupperMarker $guest "LogNet: Browse: 127\.0\.0\.1:$Port\b"
    Wait-SupperMarker $guest 'Lastwatch party client ready\. Assigned slot 1\.'
    foreach ($stage in 'BEGIN','ASK','CHAIR','RADIO','REPLY','PARK','RIME','SPEND','WARD','NIGHT','FAR','NEAR','HELPED','AGAIN','EMPTY') {
        foreach ($item in $children) { Wait-SupperMarker $item "LASTWATCH SUPPERNET $stage slot=\d " }
    }
    Wait-SupperMarker $guest 'LASTWATCH SUPPERNET PASS slot=1 '
    Wait-SupperMarker $listener 'LASTWATCH SUPPERNET PASS slot=0 '
    foreach ($item in $children) {
        $remaining = [int][Math]::Max(0.0,($deadline-[DateTime]::UtcNow).TotalMilliseconds)
        if (!$item.process.WaitForExit([Math]::Min(45000,$remaining)) -or $item.process.ExitCode -ne 0) {
            throw "$($item.role) did not exit cleanly."
        }
    }
    Update-SupperLogs
    $server = Read-SupperEvidence $listener 0
    $client = Read-SupperEvidence $guest 1
    if ($server.final.seed -ne $client.final.seed -or $server.processId -eq $client.processId -or
        $listener.events -notmatch "LASTWATCH started seed $($server.final.seed) story 0 roster 1\b") {
        throw 'Both sides must run in the same hosted valley as separate processes.'
    }
    foreach ($i in 1..($server.timeline.Count-2)) {
        foreach ($key in 'day','night','songH','songG','memH','memG','noteH','noteG','lightG','spellH','castsH','castsG','ward') {
            if ($null -eq $server.timeline[$i].$key -or $server.timeline[$i].$key -ne $client.timeline[$i].$key) {
                throw "Divergent $key at $($server.timeline[$i].event)."
            }
        }
    }
    $evidence = [ordered]@{
        result='PASS'; mode=$mode; started=$start.ToString('o'); completed=[DateTime]::UtcNow.ToString('o')
        address='127.0.0.1'; port=$Port; transport='Unreal IP loopback'; steam=$false
        seed=$server.final.seed; participants=@($server,$client)
        checks=@('guest asks Jo and finds chair and radio','personal story stays on guest',
            'host spends light through six ordinary casts','distant guest cannot help',
            'same ward succeeds nearby','separate sender and recipient notices',
            'guest light remains untouched','spent helping cannot cover a second spell')
    }
    $evidence | ConvertTo-Json -Depth 6 | Set-Content -LiteralPath (Join-Path $folder 'evidence.json') -Encoding utf8
    Write-Output "PASS  Guest learned the supper song. The ward worked only in reach. Both peers confirmed the single helping. Evidence in $folder"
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
