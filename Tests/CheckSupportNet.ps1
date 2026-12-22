#requires -Version 7.0
# A guest helps for one night, then stays idle for the next one. Only the
# listener owns the simulation. This script observes logs and never drives UE
# via the desktop, a console connection, saved games or debug commands.
[CmdletBinding()]
param(
    [ValidateSet(18886)][int]$Port = 18886,
    [ValidateRange(140,600)][int]$TimeoutSeconds = 240,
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
$folder = Join-Path $root ('Saved\Checks\SupportNet-' + $start.ToString('yyyyMMdd-HHmmss-fff'))
New-Item -ItemType Directory -Path $folder | Out-Null
$children = [Collections.Generic.List[object]]::new()
$gate = [Threading.Mutex]::new($false,"Local\LastwatchLoopback_$Port")
$locked = $false
$failure = 'LASTWATCH SUPPORTNET FAIL|LASTWATCH started seed 0\b|Lastwatch joined slot [2-9]|Lastwatch rejected an incomplete world update|Lastwatch could not encode a valid snapshot|Fatal error:|Assertion failed:|Ensure condition failed:'
$signals = "$failure|LASTWATCH SUPPORTNET|LASTWATCH SUPPORT STUDY|Lastwatch party (host|client) ready|LASTWATCH started seed|IpNetDriver listening|Created socket for bind address|LogNet: Browse: 127\."

function Start-SupportParticipant([string]$Role) {
    $base = Join-Path $folder $Role
    $work = Join-Path $base 'Work'
    $userDir = Join-Path $base 'Profile'
    New-Item -Path $work,$userDir -ItemType Directory -Force | Out-Null
    $log = Join-Path $base 'engine.log'
    $flags = $prefix + @('-WatchRoomProbe','-WatchSeededNet','-WatchSupportNet',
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

function Update-SupportLogs {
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

function Wait-SupportMarker($Participant,[string]$Pattern) {
    do {
        Update-SupportLogs
        if ($Participant.events -match $Pattern) { return }
        if ($Participant.process.HasExited) { break }
        foreach ($item in $children) {
            if ($item.process.HasExited -and $item.events -notmatch 'LASTWATCH SUPPORTNET PASS ') {
                throw "Premature exit in $($item.role). See $($item.log)"
            }
        }
        Start-Sleep -Milliseconds 650
    } while ([DateTime]::UtcNow -lt $deadline)
    throw "Missing '$Pattern' in $($Participant.log)"
}

function Read-SupportEvidence($Participant,[int]$Slot) {
    $lines = @($Participant.events -split '\r?\n' | Where-Object { $_ -match 'LASTWATCH SUPPORTNET ' })
    $timeline = @()
    foreach ($line in $lines) {
        $entry = [regex]::Match($line,'^\[(?<utc>\d{4}\.\d\d\.\d\d-\d\d\.\d\d\.\d\d:\d{3})\].*LASTWATCH SUPPORTNET (?<event>[A-Z]+) (?<detail>.+)$')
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
    $expected = 'BEGIN FIRST TAG FINISH DAWN SECOND IDLE PASS'
    if (($timeline.event -join ' ') -ne $expected) { throw "Incomplete two-night watch on slot $Slot" }
    $at = @{}
    foreach ($entry in $timeline) { $at[$entry.event]=$entry }
    if ($at.BEGIN.host -ne (1-$Slot) -or $at.BEGIN.peers -ne 2 -or $at.BEGIN.loopback -ne 1 -or
        $at.BEGIN.port -ne $Port -or $at.BEGIN.seed -ne 1048 -or $at.PASS.seed -ne $at.BEGIN.seed -or
        $at.PASS.checks -lt 150 -or $at.PASS.maxBytes -le 0 -or $at.PASS.maxBytes -gt 1100) {
        throw "Unexpected test room or snapshot count for slot $Slot."
    }
    $days = @{FIRST=1; TAG=1; FINISH=1; DAWN=2; SECOND=2; IDLE=3}
    foreach ($event in $days.Keys) {
        $mark = $at[$event]
        if ($mark.day -ne $days[$event] -or $mark.night -ne [int]($event -notin 'DAWN','IDLE') -or
            $mark.voted -ne [int]($event -in 'FIRST','SECOND') -or
            $mark.killsG -ne 0 -or $mark.rankG -ne 1 -or $mark.xpG -ne [int]($mark.day -ge 2) -or
            ($mark.rankH-1)*5+$mark.xpH -ne $mark.killsH) {
            throw "Incorrect vote, watch, kill count or XP balance at $event for slot $Slot."
        }
        if ($event -ne 'FIRST' -and ($mark.shotsG -ne $at.TAG.shotsG -or $mark.target -ne $at.TAG.target)) {
            throw "The guest took a second shot after the hit or the target changed at $event."
        }
    }
    if ($at.FIRST.shotsG -ne 0 -or $at.FIRST.shotsH -ne 0 -or $at.FIRST.left -lt 41 -or
        $at.TAG.shotsH -ne 0 -or $at.TAG.shotsG -lt 1 -or $at.TAG.hitsG -ne 1 -or
        $at.TAG.target -lt 0 -or $at.TAG.wounded -le 0 -or $at.TAG.wounded -ge 66 -or
        $at.TAG.killsH -ne 0 -or $at.FINISH.killsH -ne 1 -or $at.FINISH.xpH -ne 1 -or $at.FINISH.shotsH -lt 1) {
        throw 'An unassisted host shot or an unconfirmed guest hit cannot count as a shared kill.'
    }
    if ($at.DAWN.killsH -lt 3 -or $at.DAWN.age-$at.FIRST.age -lt 40 -or
        $at.SECOND.killsH -ne $at.DAWN.killsH -or $at.SECOND.left -lt 49 -or
        $at.IDLE.killsH-$at.DAWN.killsH -lt 3 -or $at.IDLE.age-$at.SECOND.age -lt 48 -or
        $at.PASS.killsG -ne 0 -or $at.PASS.killsH -ne $at.IDLE.killsH -or
        $at.PASS.shotsG -ne $at.TAG.shotsG -or $at.PASS.xpG -ne 1) {
        throw 'The same guest must earn one point on the first dawn and no extra point after the idle night.'
    }
    return [pscustomobject]@{role=$Participant.role; processId=$Participant.process.Id; timeline=$timeline; final=$at.PASS}
}

try {
    try { $locked = $gate.WaitOne(0) } catch [Threading.AbandonedMutexException] { $locked=$true }
    if (!$locked) { throw "Another local test owns port $Port." }
    $bound = [Net.NetworkInformation.IPGlobalProperties]::GetIPGlobalProperties().GetActiveUdpListeners()
    if ($bound.Port -contains $Port) { throw "UDP port $Port is already in use." }
    Write-Host "Support check in $folder on 127.0.0.1 port $Port"
    $listener = Start-SupportParticipant 'Listen'
    Wait-SupportMarker $listener "Created socket for bind address: 127\.0\.0\.1:$Port\b"
    Wait-SupportMarker $listener "IpNetDriver listening on port $Port\b"
    Wait-SupportMarker $listener 'LASTWATCH SUPPORT STUDY listening for loopback client'
    Wait-SupportMarker $listener 'LASTWATCH started seed [1-9]\d* story 0 roster 1\b'
    Wait-SupportMarker $listener 'Lastwatch party host ready'
    $guest = Start-SupportParticipant 'Peer'
    Wait-SupportMarker $guest "LogNet: Browse: 127\.0\.0\.1:$Port\b"
    Wait-SupportMarker $guest 'Lastwatch party client ready\. Assigned slot 1\.'
    foreach ($stage in 'BEGIN','FIRST','TAG','FINISH','DAWN','SECOND','IDLE') {
        foreach ($item in $children) { Wait-SupportMarker $item "LASTWATCH SUPPORTNET $stage slot=\d " }
    }
    Wait-SupportMarker $guest 'LASTWATCH SUPPORTNET PASS slot=1 '
    Wait-SupportMarker $listener 'LASTWATCH SUPPORTNET PASS slot=0 '
    foreach ($item in $children) {
        $remaining = [int][Math]::Max(0.0,($deadline-[DateTime]::UtcNow).TotalMilliseconds)
        if (!$item.process.WaitForExit([Math]::Min(45000,$remaining)) -or $item.process.ExitCode -ne 0) {
            throw "$($item.role) did not exit cleanly."
        }
    }
    Update-SupportLogs
    $server = Read-SupportEvidence $listener 0
    $client = Read-SupportEvidence $guest 1
    if ($server.final.seed -ne $client.final.seed -or $server.processId -eq $client.processId -or
        $listener.events -notmatch "LASTWATCH started seed $($server.final.seed) story 0 roster 1\b") {
        throw 'Both sides must run in the same hosted valley as separate processes.'
    }
    foreach ($i in 1..($server.timeline.Count-2)) {
        foreach ($key in 'day','night','target','wounded','shotsG','shotsH','killsG','killsH','rankG','rankH','xpG','xpH') {
            if ($null -eq $server.timeline[$i].$key -or $server.timeline[$i].$key -ne $client.timeline[$i].$key) {
                throw "Divergent $key at $($server.timeline[$i].event)."
            }
        }
    }
    $evidence = [ordered]@{
        result='PASS'; mode=$mode; started=$start.ToString('o'); completed=[DateTime]::UtcNow.ToString('o')
        address='127.0.0.1'; port=$Port; transport='Unreal IP loopback'; steam=$false
        seed=$server.final.seed; participants=@($server,$client)
        checks=@('guest assigned slot 1 across both dawns','two majority votes','guest wounds a live foe',
            'host finishes the same foe','guest gains no immediate kill or XP',
            'first dawn grants one guest XP','idle night grants none','host keeps ordinary kill XP')
    }
    $evidence | ConvertTo-Json -Depth 6 | Set-Content -LiteralPath (Join-Path $folder 'evidence.json') -Encoding utf8
    Write-Output "PASS  Guest earned 1 assist XP at first dawn, 0 additional XP after the idle watch. Evidence in $folder"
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
