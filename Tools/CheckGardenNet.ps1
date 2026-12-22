#requires -Version 7.0
# Real-time two-controller run, using an existing Development build. Only the
# listener owns the simulation. This script observes logs and never drives UE
# via the desktop, a console connection, saved games or debug commands.
[CmdletBinding()]
param(
    [ValidateRange(10000,29999)][int]$Port = 18881,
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
$folder = Join-Path $root ('Saved\Checks\GardenNet-' + $start.ToString('yyyyMMdd-HHmmss-fff'))
New-Item -ItemType Directory -Path $folder | Out-Null
$children = [Collections.Generic.List[object]]::new()
$gate = [Threading.Mutex]::new($false,"Local\LastwatchLoopback_$Port")
$locked = $false
$failure = 'LASTWATCH GARDENNET FAIL|LASTWATCH started seed 0\b|Lastwatch joined slot [2-9]|Lastwatch rejected an incomplete world update|Lastwatch could not encode a valid snapshot|Fatal error:|Assertion failed:|Ensure condition failed:'
$signals = "$failure|LASTWATCH GARDENNET|LASTWATCH GARDEN STUDY|Lastwatch party (host|client) ready|LASTWATCH started seed|IpNetDriver listening|Created socket for bind address|LogNet: Browse: 127\."

function Start-GardenParticipant([string]$Role) {
    $base = Join-Path $folder $Role
    $work = Join-Path $base 'Work'
    $userDir = Join-Path $base 'Profile'
    New-Item -Path $work,$userDir -ItemType Directory -Force | Out-Null
    $log = Join-Path $base 'engine.log'
    $flags = $prefix + @('-WatchRoomProbe','-WatchSeededNet','-WatchGardenNet',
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

function Update-GardenLogs {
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

function Wait-GardenMarker($Participant,[string]$Pattern) {
    do {
        Update-GardenLogs
        if ($Participant.events -match $Pattern) { return }
        if ($Participant.process.HasExited) { break }
        foreach ($item in $children) {
            if ($item.process.HasExited -and $item.events -notmatch 'LASTWATCH GARDENNET PASS ') {
                throw "Premature exit in $($item.role). See $($item.log)"
            }
        }
        Start-Sleep -Milliseconds 650
    } while ([DateTime]::UtcNow -lt $deadline)
    throw "Missing '$Pattern' in $($Participant.log)"
}

function Read-GardenEvidence($Participant,[int]$Slot) {
    $lines = @($Participant.events -split '\r?\n' | Where-Object { $_ -match 'LASTWATCH GARDENNET ' })
    $timeline = @()
    foreach ($line in $lines) {
        $entry = [regex]::Match($line,'^\[(?<utc>\d{4}\.\d\d\.\d\d-\d\d\.\d\d\.\d\d:\d{3})\].*LASTWATCH GARDENNET (?<event>[A-Z]+) (?<detail>.+)$')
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
    $sequence = 'BEGIN PLOT HARVEST GRUBS RUSH REPEAT MINT DUSK SPEND LIGHT DAWN RETURN REAP TILL GUARD DIVIDE OUTER CENTRE BUILD SECOND CONTROL BASELINE HIT PASS'
    if (($timeline.event -join ' ') -ne $sequence) { throw "Incomplete observation sequence in $($Participant.log)" }
    $at = @{}
    foreach ($entry in $timeline) { $at[$entry.event] = $entry }
    $seed = $at.BEGIN.seed
    if ($seed -lt 1 -or $at.PASS.seed -ne $seed -or $at.BEGIN.host -ne (1-$Slot) -or
        $at.BEGIN.peers -ne 2 -or $at.BEGIN.loopback -ne 1 -or $at.PASS.day -ne 2 -or
        $at.PASS.checks -lt 440 -or $at.PASS.maxBytes -lt 1 -or $at.PASS.maxBytes -gt 1100 -or
        $at.PASS.crop -ne 1 -or $at.PASS.kind -notin 0,1 -or $at.PASS.lane -notin 0,1,2) {
        throw "Final state incomplete at $($Participant.log)"
    }

    # Reconstruct the bed and ledger from actions. A repeated stake cannot
    # add resources, a replacement cannot consume grubs, and neither lasts
    # past dawn. Every observation is validated in each process.
    $actions = @{HARVEST=0; GRUBS=1; RUSH=0; REPEAT=1; MINT=1; REAP=1; TILL=0; GUARD=1; BUILD=1}
    foreach ($name in $actions.Keys) {
        if ($at[$name].sent -ne [int]($Slot -eq $actions[$name])) { throw "Wrong player at $name." }
    }
    foreach ($name in 'DUSK','SPEND','OUTER','SECOND','CONTROL') {
        if ($at[$name].sent -ne 1) { throw "Missing joint input at $name." }
    }
    $day=1
    $ripe=1
    $grubs=0
    $crop=0
    $wood=2
    $night=0
    $casts=0
    foreach ($row in $timeline[1..($timeline.Count-2)]) {
        $name=$row.event
        switch ($name) {
            {$_ -in 'HARVEST','REAP'} { $wood+=4; $ripe=0 }
            {$_ -in 'GRUBS','TILL'} { $grubs=1 }
            {$_ -in 'RUSH','GUARD'} { $crop=1 }
            MINT { $crop=2 }
            {$_ -in 'DUSK','SECOND'} { $night=1 }
            {$_ -in 'SPEND','CONTROL'} { $casts++ }
            DAWN { $day=2; $night=0; $crop=0; $ripe=1; $grubs=0; $wood+=2 }
            OUTER { $wood-=4 }
            BUILD { $wood-=2 }
        }
        $expected = @{day=$day; night=$night; crop=$crop; ripe=$ripe; grubs=$grubs;
                      wood=$wood; castsH=$casts; castsG=$casts}
        foreach ($key in $expected.Keys) {
            if ($row.$key -ne $expected[$key]) { throw "Bad $key at $name." }
        }
        if ($day -eq 1 -and ($row.shotsH -ne 0 -or $row.shotsG -ne 0 -or
            $row.killsH -ne 0 -or $row.killsG -ne 0)) { throw 'Combat altered the light measurement.' }
        if ($day -eq 2 -and ($row.shotsH -ne $at.DAWN.shotsH -or $row.shotsG -ne $at.DAWN.shotsG -or
            $row.killsH -ne $at.DAWN.killsH -or $row.killsG -ne $at.DAWN.killsG)) {
            throw 'Weapon or kill feedback during control night.'
        }
    }
    if ($at.RUSH.rowH -ne 1 -or $at.REPEAT.rowH -ne 1 -or $at.REPEAT.rowG -ne 1 -or
        $at.REPEAT.noticeG-$at.REPEAT.noticeH -le .20 -or $at.MINT.rowG -ne 2 -or
        $at.MINT.rowH -ne 1 -or $at.GUARD.rowG -ne 1 -or
        $at.DAWN.killsH -lt 1 -or $at.DAWN.killsG -lt 1 -or
        $at.DAWN.age-$at.DUSK.age -lt 40 -or $at.DAWN.age-$at.DUSK.age -gt 43) {
        throw 'Row selection, independent confirmation or full first night unverified.'
    }
    # Both keepers must recover the same ten points after identical ward
    # casts, with no kills, gear changes, or casts between samples.
    foreach ($step in 'DUSK','SPEND','LIGHT','SECOND','CONTROL','BASELINE') {
        $level = if ($step -in 'DUSK','SECOND') {100} elseif ($step -in 'SPEND','CONTROL') {70} else {80}
        if ($at[$step].lightH -ne $level -or $at[$step].lightG -ne $level) { throw "Wrong light at $step." }
    }
    $mint=$at.LIGHT.age-$at.SPEND.age
    $normal=$at.BASELINE.age-$at.CONTROL.age
    if ([Math]::Abs($mint-10.0/3) -gt .33 -or [Math]::Abs($normal-5.0) -gt .33 -or
        [Math]::Abs($at.PASS.mint-$mint) -gt .005 -or [Math]::Abs($at.PASS.basic-$normal) -gt .005) {
        throw 'Shifts in regeneration do not match 3 versus 2 light per second.'
    }
    $gateName=@('gateA','gateB','gateC')[[int]$at.PASS.lane]
    $normalDamage=10+5*$at.PASS.kind
    if ($at.OUTER.gateA -ne 60 -or $at.OUTER.gateB -ne 0 -or $at.OUTER.gateC -ne 60 -or
        $at.SECOND.gateA -ne 60 -or $at.SECOND.gateB -ne 60 -or $at.SECOND.gateC -ne 60 -or
        $at.PASS.damage -ne $normalDamage-1 -or $at.HIT.$gateName -ne 60-$at.PASS.damage) {
        throw 'First gate hit did not match the attacking species and binding rush protection.'
    }
    return [pscustomobject]@{role=$Participant.role; processId=$Participant.process.Id; timeline=$timeline; final=$at.PASS}
}

try {
    try { $locked = $gate.WaitOne(0) } catch [Threading.AbandonedMutexException] { $locked=$true }
    if (!$locked) { throw "Another local test owns port $Port. Choose a distinct port." }
    $bound = [Net.NetworkInformation.IPGlobalProperties]::GetIPGlobalProperties().GetActiveUdpListeners()
    if ($bound.Port -contains $Port) { throw "UDP port $Port is already in use." }
    Write-Host "Garden check in $folder on 127.0.0.1 port $Port"
    $listener = Start-GardenParticipant 'Listen'
    Wait-GardenMarker $listener "Created socket for bind address: 127\.0\.0\.1:$Port\b"
    Wait-GardenMarker $listener "IpNetDriver listening on port $Port\b"
    Wait-GardenMarker $listener 'LASTWATCH GARDEN STUDY listening for loopback client'
    Wait-GardenMarker $listener 'LASTWATCH started seed [1-9]\d* story 0 roster 1\b'
    Wait-GardenMarker $listener 'Lastwatch party host ready'
    $guest = Start-GardenParticipant 'Peer'
    Wait-GardenMarker $guest "LogNet: Browse: 127\.0\.0\.1:$Port\b"
    Wait-GardenMarker $guest 'Lastwatch party client ready\. Assigned slot 1\.'
    foreach ($stage in 'BEGIN','GRUBS','RUSH','REPEAT','MINT','SPEND','LIGHT','DAWN','GUARD','BUILD','BASELINE','HIT') {
        foreach ($item in $children) { Wait-GardenMarker $item "LASTWATCH GARDENNET $stage slot=\d " }
    }
    Wait-GardenMarker $guest 'LASTWATCH GARDENNET PASS slot=1 '
    Wait-GardenMarker $listener 'LASTWATCH GARDENNET PASS slot=0 '
    foreach ($item in $children) {
        $remaining = [int][Math]::Max(0.0,($deadline-[DateTime]::UtcNow).TotalMilliseconds)
        if (!$item.process.WaitForExit([Math]::Min(45000,$remaining)) -or $item.process.ExitCode -ne 0) {
            throw "$($item.role) did not exit cleanly."
        }
    }
    Update-GardenLogs
    $server = Read-GardenEvidence $listener 0
    $client = Read-GardenEvidence $guest 1
    if ($server.final.seed -ne $client.final.seed -or $server.processId -eq $client.processId -or
        $listener.events -notmatch "LASTWATCH started seed $($server.final.seed) story 0 roster 1\b") {
        throw 'Both sides must run in the same hosted valley as separate processes.'
    }
    foreach ($i in 1..($server.timeline.Count-2)) {
        foreach ($key in 'day','night','ripe','grubs','crop','wood','gateA','gateB','gateC','castsH','castsG','shotsH','shotsG','killsH','killsG') {
            if ($null -eq $server.timeline[$i].$key -or $server.timeline[$i].$key -ne $client.timeline[$i].$key) {
                throw "Divergent $key at $($server.timeline[$i].event)."
            }
        }
    }
    foreach ($key in 'lane','kind','damage','crop') {
        if ($server.final.$key -ne $client.final.$key) { throw "Final $key diverged between peers." }
    }
    $evidence = [ordered]@{
        result='PASS'; mode=$mode; started=$start.ToString('o'); completed=[DateTime]::UtcNow.ToString('o')
        address='127.0.0.1'; port=$Port; transport='Unreal IP loopback'; steam=$false
        seed=$server.final.seed; participants=@($server,$client)
        checks=@('harvest and till on alternating players','two roles select the same row once',
            'guest replaces rush with mint','grubs and timber preserved','identical ward expenditures',
            '3 light per second with lamp mint','first complete night and dawn reset',
            'plant binding rush','both build gates','2 light per second without mint',
            'one point less damage on an observed attacker strike')
    }
    $evidence | ConvertTo-Json -Depth 6 | Set-Content -LiteralPath (Join-Path $folder 'evidence.json') -Encoding utf8
    Write-Output "PASS  Shared planting, 3 versus 2 light per second, dawn reset and a reduced gate hit. Evidence in $folder"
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
