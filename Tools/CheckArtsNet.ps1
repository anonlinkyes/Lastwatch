#requires -Version 7.0
# Real-time two-controller run, using an existing Development build. Only the
# listener owns the simulation. This script observes logs and never drives UE
# via the desktop, a console connection, saved games or debug commands.
[CmdletBinding()]
param(
    [ValidateRange(10000,29999)][int]$Port = 18869,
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
$folder = Join-Path $root ('Saved\Checks\ArtsNet-' + $start.ToString('yyyyMMdd-HHmmss-fff'))
New-Item -ItemType Directory -Path $folder | Out-Null
$children = [Collections.Generic.List[object]]::new()
$gate = [Threading.Mutex]::new($false,"Local\LastwatchLoopback_$Port")
$locked = $false
$failure = 'LASTWATCH ARTSNET FAIL|LASTWATCH started seed [1-9]|Lastwatch joined slot [2-9]|Lastwatch rejected an incomplete world update|Lastwatch could not encode a valid snapshot|Fatal error:|Assertion failed:|Ensure condition failed:'
$signals = "$failure|LASTWATCH ARTSNET|LASTWATCH ARTS STUDY|Lastwatch party (host|client) ready|LASTWATCH started seed|IpNetDriver listening|Created socket for bind address|LogNet: Browse: 127\."

function Start-ArtsParticipant([string]$Role) {
    $base = Join-Path $folder $Role
    $work = Join-Path $base 'Work'
    $userDir = Join-Path $base 'Profile'
    New-Item -Path $work,$userDir -ItemType Directory -Force | Out-Null
    $log = Join-Path $base 'engine.log'
    $flags = $prefix + @('-WatchRoomProbe','-WatchArtsNet',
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

function Update-ArtsLogs {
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

function Wait-ArtsMarker($Participant,[string]$Pattern) {
    do {
        Update-ArtsLogs
        if ($Participant.events -match $Pattern) { return }
        if ($Participant.process.HasExited) { break }
        foreach ($item in $children) {
            if ($item.process.HasExited -and $item.events -notmatch 'LASTWATCH ARTSNET PASS ') {
                throw "Premature exit in $($item.role). See $($item.log)"
            }
        }
        Start-Sleep -Milliseconds 650
    } while ([DateTime]::UtcNow -lt $deadline)
    throw "Missing '$Pattern' in $($Participant.log)"
}

function Read-ArtsEvidence($Participant,[int]$Slot) {
    $lines = @($Participant.events -split '\r?\n' | Where-Object { $_ -match 'LASTWATCH ARTSNET ' })
    $timeline = @()
    foreach ($line in $lines) {
        $entry = [regex]::Match($line,'^\[(?<utc>\d{4}\.\d\d\.\d\d-\d\d\.\d\d\.\d\d:\d{3})\].*LASTWATCH ARTSNET (?<event>[A-Z]+) (?<detail>.+)$')
        if (!$entry.Success) { throw "Invalid UTC marker in $($Participant.log)" }
        $fields = [ordered]@{ utc=$entry.Groups['utc'].Value; event=$entry.Groups['event'].Value }
        foreach ($kv in [regex]::Matches($entry.Groups['detail'].Value,'(?<key>\w+)=(?<val>-?\d+(?:\.\d+)?)')) {
            $fields[$kv.Groups['key'].Value] = [double]::Parse($kv.Groups['val'].Value,[cultureinfo]::InvariantCulture)
        }
        if (!$fields.Contains('slot') -or $fields.slot -ne $Slot) { throw "Wrong owner in $line" }
        $timeline += [pscustomobject]$fields
    }
    $sequence = 'BEGIN GIFT PISTOL SHOT STOW DRAW RIFLE BOOK PRICE DUSK MEND FIRE FROST STRIKE WARD GUARD ARC REBIND NEEDLE DEEP MISS CHILL SECOND BLOCK ONCE THIRD LAMP LIGHT PASS'
    if (($timeline.event -join ' ') -ne $sequence) { throw "Incomplete observation sequence in $($Participant.log)" }
    $at = @{}
    foreach ($entry in $timeline) { $at[$entry.event] = $entry }
    $expected = @{
        BEGIN = @{host=1-$Slot; peers=2; classic=1; loopback=1}
        GIFT = @{charges=8}
        PISTOL = @{gun=3; parts=10; ammo=11; charges=6}
        SHOT = @{gun=3; parts=10; ammo=10}
        STOW = @{gun=12; other=3; stowed=10; stored=10}
        DRAW = @{gun=3; parts=10; ammo=10}
        RIFLE = @{gun=0; parts=7; ammo=12}
        BOOK = @{bound=8; casts=0; hp=100; energy=100}
        PRICE = @{bound=8; last=8; casts=1; hp=94; hit=0; marks=0; ready=-1}
        DUSK = @{hp=94; casts=1}
        # Practice uses two bits each in ward, fire, ice, arc, blood order.
        MEND = @{last=8; casts=2; hp=100; hit=1; enemy=27; marks=256}
        FIRE = @{last=1; casts=3; hit=1; marks=260}
        FROST = @{last=2; casts=4; hit=1; enemy=32; kills=1; marks=276}
        STRIKE = @{hp=90; hostCasts=0; ward=0}
        WARD = @{hp=90; hostCasts=1; hostMarks=0}
        GUARD = @{hp=85; bound=3; hostCasts=1; hostMarks=1}
        ARC = @{hp=85; casts=5; last=3; hit=1; kills=2; marks=340}
        REBIND = @{hp=85; casts=5; last=3; bound=0; shots=1; kills=2; hostCasts=1; gun=0; parts=7; marks=340}
        NEEDLE = @{marks=356; ready=-1; hostMarks=1; casts=6; last=2; hit=1; kills=3}
        DEEP = @{marks=372; ready=2; hostMarks=1; casts=7; last=2; hit=1; shots=1}
        MISS = @{marks=372; ready=2; shots=2; ammo=11}
        CHILL = @{marks=372; ready=-1; shots=3; ammo=10; enemy=38}
        SECOND = @{hostCasts=2; hostMarks=1; hostReady=-1}
        BLOCK = @{hostCasts=2; hostMarks=2; hostReady=-1}
        ONCE = @{hostCasts=2; hostMarks=2; hostReady=-1}
        THIRD = @{hostCasts=3; hostMarks=2; hostReady=-1}
        LAMP = @{hostCasts=3; hostMarks=3; hostReady=0; hostShots=0}
        LIGHT = @{hostCasts=3; hostMarks=3; hostReady=-1; hostShots=1; enemy=34}
        PASS = @{casts=7; hostCasts=3; shots=3; kills=3; gun=0; parts=7; recovery=1
                 marks=372; ready=-1; hostShots=1; hostMarks=3; hostReady=-1
                 books=31*$Slot; benches=2*$Slot; locked=$Slot; early=$Slot}
    }
    foreach ($name in $expected.Keys) {
        foreach ($key in $expected[$name].Keys) {
            if ($at[$name].$key -ne $expected[$name][$key]) {
                throw "Unexpected $name $key in $($Participant.log)"
            }
        }
    }
    if ($at.PRICE.energy -lt 76 -or $at.PRICE.energy -gt 78 -or $at.FIRE.enemy -le 0 -or
        $at.FIRE.enemy -gt 26.1 -or $at.WARD.ward -le 0 -or $at.GUARD.ward -le 0 -or
        $at.GUARD.gap -gt 3 -or [Math]::Abs($at.ARC.enemy - 35.6) -gt .09 -or
        $at.PASS.checks -lt 55 -or $at.PASS.maxBytes -lt 1 -or $at.PASS.maxBytes -gt 1100) {
        throw "Unproven cast, ward, chain or transport outcome in $($Participant.log)"
    }
    $restored = $at.LIGHT.hostEnergy - $at.LAMP.hostEnergy
    if ($at.DUSK.energy -lt 93 -or $at.DEEP.chill -lt 3 -or $at.CHILL.chill -lt 3 -or
        [Math]::Abs($at.DEEP.enemy - 1.6) -gt .09 -or $at.BLOCK.hp -ne ($at.SECOND.hp-5) -or
        $at.ONCE.hp -ne ($at.SECOND.hp-10) -or $at.LAMP.hp -ne ($at.THIRD.hp-5) -or
        $at.BLOCK.ward -le 0 -or $at.ONCE.ward -le 0 -or $at.LAMP.ward -le 0 -or
        $restored -lt 14 -or $restored -gt 16 -or ($at.LIGHT.age-$at.LAMP.age) -gt 1) {
        throw "Unproven practice progression, ward or light return in $($Participant.log)"
    }
    return [pscustomobject]@{role=$Participant.role; processId=$Participant.process.Id; timeline=$timeline; final=$at.PASS}
}

try {
    try { $locked = $gate.WaitOne(0) } catch [Threading.AbandonedMutexException] { $locked=$true }
    if (!$locked) { throw "Another local test owns port $Port. Choose a distinct port." }
    $bound = [Net.NetworkInformation.IPGlobalProperties]::GetIPGlobalProperties().GetActiveUdpListeners()
    if ($bound.Port -contains $Port) { throw "UDP port $Port is already in use." }
    Write-Host "Arts check in $folder on 127.0.0.1 port $Port"
    $listener = Start-ArtsParticipant 'Listen'
    Wait-ArtsMarker $listener "Created socket for bind address: 127\.0\.0\.1:$Port\b"
    Wait-ArtsMarker $listener "IpNetDriver listening on port $Port\b"
    Wait-ArtsMarker $listener 'LASTWATCH ARTS STUDY listening for loopback client'
    Wait-ArtsMarker $listener 'Lastwatch party host ready'
    $guest = Start-ArtsParticipant 'Peer'
    Wait-ArtsMarker $guest "LogNet: Browse: 127\.0\.0\.1:$Port\b"
    Wait-ArtsMarker $guest 'Lastwatch party client ready\. Assigned slot 1\.'
    foreach ($stage in 'BEGIN','DUSK','GUARD','DEEP','CHILL','LAMP','LIGHT') {
        foreach ($item in $children) { Wait-ArtsMarker $item "LASTWATCH ARTSNET $stage slot=\d " }
    }
    Wait-ArtsMarker $guest 'LASTWATCH ARTSNET PASS slot=1 '
    Wait-ArtsMarker $listener 'LASTWATCH ARTSNET PASS slot=0 '
    foreach ($item in $children) {
        $remaining = [int][Math]::Max(0.0,($deadline-[DateTime]::UtcNow).TotalMilliseconds)
        if (!$item.process.WaitForExit([Math]::Min(45000,$remaining)) -or $item.process.ExitCode -ne 0) {
            throw "$($item.role) did not exit cleanly."
        }
    }
    Update-ArtsLogs
    $server = Read-ArtsEvidence $listener 0
    $client = Read-ArtsEvidence $guest 1
    foreach ($i in 1..($server.timeline.Count-2)) {
        foreach ($key in 'hp','casts','last','bound','hostCasts','gun','parts','ammo','kills',
                         'shots','marks','ready','hostShots','hostMarks','hostReady') {
            if ($server.timeline[$i].$key -ne $client.timeline[$i].$key) {
                throw "Divergent $key at $($server.timeline[$i].event)."
            }
        }
    }
    $evidence = [ordered]@{
        result='PASS'; mode=$mode; started=$start.ToString('o'); completed=[DateTime]::UtcNow.ToString('o')
        address='127.0.0.1'; port=$Port; transport='Unreal IP loopback'; steam=$false
        participants=@($server,$client)
        checks=@('two workbench fits','one pistol shot','swap out and back with magazine and attachments',
            'five spellbook schools','locked blood tier','ally is not a drain target','blood price and recovery',
            'shared cooldown','burn kill','frost slow','10 damage before ward','5 damage under allied ward',
            'direct arc kill','lightning chains to a second lane','rebinding preserves the last cast',
            'guest frost marks and charge','miss preserves charge','ordinary guest round chills a fresh enemy',
            'two blocks train a ward only once','host ward trained on allied damage','host weapon returns light')
    }
    $evidence | ConvertTo-Json -Depth 6 | Set-Content -LiteralPath (Join-Path $folder 'evidence.json') -Encoding utf8
    Write-Output "PASS  Both peers saw five schools, both refits, allied protection, Deep frost and Lamplighter. Evidence in $folder"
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
