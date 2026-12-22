#requires -Version 7.0
# Real-time two-controller run, using an existing Development build. Only the
# listener owns the simulation. This script observes logs and never drives UE
# via the desktop, a console connection, saved games or debug commands.
[CmdletBinding()]
param(
    [ValidateRange(10000,29999)][int]$Port = 18877,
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
$folder = Join-Path $root ('Saved\Checks\CreelNet-' + $start.ToString('yyyyMMdd-HHmmss-fff'))
New-Item -ItemType Directory -Path $folder | Out-Null
$children = [Collections.Generic.List[object]]::new()
$gate = [Threading.Mutex]::new($false,"Local\LastwatchLoopback_$Port")
$locked = $false
$failure = 'LASTWATCH CREELNET FAIL|LASTWATCH started seed 0\b|Lastwatch joined slot [2-9]|Lastwatch rejected an incomplete world update|Lastwatch could not encode a valid snapshot|Fatal error:|Assertion failed:|Ensure condition failed:'
$signals = "$failure|LASTWATCH CREELNET|LASTWATCH CREEL STUDY|Lastwatch party (host|client) ready|LASTWATCH started seed|IpNetDriver listening|Created socket for bind address|LogNet: Browse: 127\."

function Start-CreelParticipant([string]$Role) {
    $base = Join-Path $folder $Role
    $work = Join-Path $base 'Work'
    $userDir = Join-Path $base 'Profile'
    New-Item -Path $work,$userDir -ItemType Directory -Force | Out-Null
    $log = Join-Path $base 'engine.log'
    $flags = $prefix + @('-WatchRoomProbe','-WatchSeededNet','-WatchCreelNet',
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

function Update-CreelLogs {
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

function Wait-CreelMarker($Participant,[string]$Pattern) {
    do {
        Update-CreelLogs
        if ($Participant.events -match $Pattern) { return }
        if ($Participant.process.HasExited) { break }
        foreach ($item in $children) {
            if ($item.process.HasExited -and $item.events -notmatch 'LASTWATCH CREELNET PASS ') {
                throw "Premature exit in $($item.role). See $($item.log)"
            }
        }
        Start-Sleep -Milliseconds 650
    } while ([DateTime]::UtcNow -lt $deadline)
    throw "Missing '$Pattern' in $($Participant.log)"
}

# Replay the visible first-day gauge independently. A keeper must be
# traceable to one input in each window, even on a reverse reel.
function Test-CreelBand([long]$Seed,[int]$Fisher,[int]$Code,[bool]$Reel) {
    $state = $Seed -bxor 2654435769L -bxor (2246822507L * $Fisher)
    $state = ($state * 1664525L + 1013904223L) % 4294967296L
    if ($Reel) { $state = ($state * 1664525L + 1013904223L) % 4294967296L }
    $roll = $state -shr 8
    if ($Reel) {
        $on = 0.74 + 0.12 * ($roll % 10)
        $off = $on + 0.65
        $span = 2.91
        $at = ($Code-121)*0.04
    } else {
        $on = 1.76 + 0.14 * ($roll % 10)
        $off = $on + 1.14
        $span = $off + 0.22
        $at = ($Code-1)*0.04
    }
    # Reflecting both needle and interval preserves distance to the middle.
    return ($at -ge $on -and $at -le $off -and
        [Math]::Abs($at-($on+$off)/2) -le 0.05001*$span)
}

function Read-CreelEvidence($Participant,[int]$Slot) {
    $lines = @($Participant.events -split '\r?\n' | Where-Object { $_ -match 'LASTWATCH CREELNET ' })
    $timeline = @()
    foreach ($line in $lines) {
        $entry = [regex]::Match($line,'^\[(?<utc>\d{4}\.\d\d\.\d\d-\d\d\.\d\d\.\d\d:\d{3})\].*LASTWATCH CREELNET (?<event>[A-Z]+) (?<detail>.+)$')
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
    $sequence = 'BEGIN PLOT HARVEST GRUBS CORNER BEND BANK FIRST BOTH ABORT GHOOK GKEEP RETURN FRESH HHOOK HKEEP BACK WEST ROAD GATE BUILD CAP HANG REFUSE STAND DUSK CLEAR RESET PASS'
    if (($timeline.event -join ' ') -ne $sequence) { throw "Incomplete observation sequence in $($Participant.log)" }
    $at = @{}
    foreach ($entry in $timeline) { $at[$entry.event] = $entry }
    $seed = $at.BEGIN.seed
    if ($seed -lt 1 -or $at.PASS.seed -ne $seed -or $at.BEGIN.host -ne (1-$Slot) -or
        $at.BEGIN.peers -ne 2 -or $at.BEGIN.loopback -ne 1 -or $at.PASS.day -ne 2 -or
        $at.PASS.checks -lt 320 -or $at.PASS.maxBytes -lt 1 -or $at.PASS.maxBytes -gt 1100 -or
        $at.PASS.shotsA -lt 1 -or $at.PASS.shotsB -lt 1 -or $at.PASS.killsA -lt 1 -or
        $at.PASS.killsB -lt 1 -or $at.PASS.core -le 0) {
        throw "Unproven session or defense in $($Participant.log)"
    }

    $issued = @{HARVEST=0; GRUBS=1; FIRST=0; BOTH=1; GHOOK=1; GKEEP=1; FRESH=0;
        HHOOK=0; HKEEP=0; BUILD=0; CAP=1; HANG=1; REFUSE=0; DUSK=1}
    $clock = -1
    foreach ($row in $timeline[1..($timeline.Count-2)]) {
        $name = $row.event
        foreach ($key in 'age','day','night','sent','press','band','a','b','rankA','rankB','readyA','readyB',
                         'grubs','bait','wood','gate','xA','yA','xB','yB') {
            if ($null -eq $row.$key) { throw "Missing $key at $name in $($Participant.log)" }
        }
        if ($row.age -le $clock) { throw "Non-monotonic match time at $name" }
        $clock = $row.age
        $mine = $issued.ContainsKey($name) -and $issued[$name] -eq $Slot
        $window = $name -in 'GHOOK','GKEEP','HHOOK','HKEEP'
        if ($row.sent -ne [int]$mine -or $row.band -ne [int]$window) { throw "Missing personal input or gauge at $name" }
        if ($mine -and $window) {
            if (!(Test-CreelBand $seed $Slot $row.press ($name -in 'GKEEP','HKEEP'))) {
                throw "Press $($row.press) was outside the indicated band at $name."
            }
        } elseif ($row.press -ne 0) { throw "Unexpected gauge input at $name" }

        $dawn = $name -in 'CLEAR','RESET'
        $expected = @{
            day=1+[int]$dawn; night=[int]($name -eq 'DUSK')
            rankA=[int]($row.age -ge $at.HKEEP.age); rankB=[int]($row.age -ge $at.GKEEP.age)
            readyA=[int]($name -in 'REFUSE','STAND'); readyB=0
            grubs=[int]($row.age -ge $at.GRUBS.age -and !$dawn)
            bait=2*[int]($name -in 'HANG','REFUSE','STAND','DUSK')
            wood=if ($dawn -or $name -eq 'BUILD') { 4 } elseif ($name -eq 'PLOT' -or $row.age -ge $at.CAP.age) { 2 } else { 6 }
        }
        if (!$dawn) { $expected.gate = 60*[int]($row.age -ge $at.BUILD.age)+60*[int]($row.age -ge $at.CAP.age) }
        foreach ($key in $expected.Keys) {
            if ($row.$key -ne $expected[$key]) { throw "Unexpected $key at $name in $($Participant.log)" }
        }
        foreach ($actor in 'a','b') {
            $code = $row.$actor
            $waiting = if ($actor -eq 'a') { $name -in 'FIRST','BOTH','FRESH' } else { $name -in 'BOTH','ABORT' }
            $reeling = if ($actor -eq 'a') { $name -eq 'HHOOK' } else { $name -eq 'GHOOK' }
            if ($waiting) { $ok = $code -ge 1 -and $code -le 120 }
            elseif ($reeling) { $ok = $code -ge 121 -and $code -le 200 }
            elseif ($dawn) { $ok = $code -eq 0 }
            elseif ($actor -eq 'b' -and $row.age -ge $at.HANG.age) { $ok = $code -eq 202 }
            else { $ok = $code -eq (201 * $row.("rank" + $actor)) }
            if (!$ok) { throw "Line $actor code $code disagrees at $name." }
        }
    }
    if ($at.BOTH.a -le $at.BOTH.b+4 -or $at.ABORT.b -le $at.BOTH.b -or
        $at.BANK.yA -lt 9.2 -or $at.BANK.yB -lt 9.2 -or $at.ABORT.yA -ge 8.9 -or $at.ABORT.yB -lt 9.2 -or
        $at.RETURN.yA -lt 9.2 -or $at.RETURN.yB -lt 9.2 -or
        $at.CLEAR.age-$at.DUSK.age -lt 40 -or $at.CLEAR.age-$at.DUSK.age -gt 43) {
        throw 'Independent cast timing, physical withdrawal, return or night duration unverified.'
    }
    return [pscustomobject]@{role=$Participant.role; processId=$Participant.process.Id; timeline=$timeline; final=$at.PASS}
}

try {
    try { $locked = $gate.WaitOne(0) } catch [Threading.AbandonedMutexException] { $locked=$true }
    if (!$locked) { throw "Another local test owns port $Port. Choose a distinct port." }
    $bound = [Net.NetworkInformation.IPGlobalProperties]::GetIPGlobalProperties().GetActiveUdpListeners()
    if ($bound.Port -contains $Port) { throw "UDP port $Port is already in use." }
    Write-Host "Creel check in $folder on 127.0.0.1 port $Port"
    $listener = Start-CreelParticipant 'Listen'
    Wait-CreelMarker $listener "Created socket for bind address: 127\.0\.0\.1:$Port\b"
    Wait-CreelMarker $listener "IpNetDriver listening on port $Port\b"
    Wait-CreelMarker $listener 'LASTWATCH CREEL STUDY listening for loopback client'
    Wait-CreelMarker $listener 'LASTWATCH started seed [1-9]\d* story 0 roster 1\b'
    Wait-CreelMarker $listener 'Lastwatch party host ready'
    $guest = Start-CreelParticipant 'Peer'
    Wait-CreelMarker $guest "LogNet: Browse: 127\.0\.0\.1:$Port\b"
    Wait-CreelMarker $guest 'Lastwatch party client ready\. Assigned slot 1\.'
    foreach ($stage in 'BEGIN','BOTH','ABORT','GKEEP','HKEEP','HANG','REFUSE','DUSK','RESET') {
        foreach ($item in $children) { Wait-CreelMarker $item "LASTWATCH CREELNET $stage slot=\d " }
    }
    Wait-CreelMarker $guest 'LASTWATCH CREELNET PASS slot=1 '
    Wait-CreelMarker $listener 'LASTWATCH CREELNET PASS slot=0 '
    foreach ($item in $children) {
        $remaining = [int][Math]::Max(0.0,($deadline-[DateTime]::UtcNow).TotalMilliseconds)
        if (!$item.process.WaitForExit([Math]::Min(45000,$remaining)) -or $item.process.ExitCode -ne 0) {
            throw "$($item.role) did not exit cleanly."
        }
    }
    Update-CreelLogs
    $server = Read-CreelEvidence $listener 0
    $client = Read-CreelEvidence $guest 1
    if ($server.final.seed -ne $client.final.seed -or $server.processId -eq $client.processId -or
        $listener.events -notmatch "LASTWATCH started seed $($server.final.seed) story 0 roster 1\b") {
        throw 'Both sides must run in the same hosted valley as separate processes.'
    }
    foreach ($i in 1..($server.timeline.Count-2)) {
        foreach ($key in 'day','night','rankA','rankB','readyA','readyB','grubs','bait','wood','gate','band') {
            if ($null -eq $server.timeline[$i].$key -or $server.timeline[$i].$key -ne $client.timeline[$i].$key) {
                throw "Divergent $key at $($server.timeline[$i].event)."
            }
        }
    }
    foreach ($key in 'shotsA','shotsB','killsA','killsB','core') {
        if ($server.final.$key -ne $client.final.$key) { throw "Dawn $key diverged between peers." }
    }
    $evidence = [ordered]@{
        result='PASS'; mode=$mode; started=$start.ToString('o'); completed=[DateTime]::UtcNow.ToString('o')
        address='127.0.0.1'; port=$Port; transport='Unreal IP loopback'; steam=$false
        seed=$server.final.seed; participants=@($server,$client)
        checks=@('host harvest','guest turns the soil for both players','separate overlapping casts',
            'host steps outside line range','guest keeps fishing and reels in','host returns and recasts',
            'both players use their own visible hook and reel windows','both rank up once',
            'guest baits a reinforced gate','host cannot spend a second fish on that gate',
            'host keeps supper at dusk','both defend for a full night','lines reset and rank retained at dawn')
    }
    $evidence | ConvertTo-Json -Depth 6 | Set-Content -LiteralPath (Join-Path $folder 'evidence.json') -Encoding utf8
    Write-Output "PASS  Independent catches, one baited gate, one fish kept for supper and matching dawn ranks. Evidence in $folder"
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
