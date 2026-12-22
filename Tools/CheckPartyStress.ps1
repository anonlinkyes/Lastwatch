#requires -Version 7.0
# One listen server, overlapping warm joins, a clean departure, and a new
# process reclaiming that slot. Uses an existing Development build only.
[CmdletBinding()]
param(
    [ValidateRange(2,10)] [int]$Players = 3,
    [ValidateRange(1,4)] [int]$JoinBurst = 2,
    [ValidateRange(0,90)] [int]$LagMs = 35,
    [ValidateRange(0,5)] [int]$LossPercent = 2,
    [ValidateRange(10000,29999)] [int]$Port = 18864,
    [ValidateRange(90,900)] [int]$TimeoutSeconds = 300,
    [string]$EngineRoot,
    [string]$PackageRoot
)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$project = Join-Path $root 'Lastwatch.uproject'
$prefix = @()
$mode = 'Development package'
if ($PackageRoot) {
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
    throw 'Supply an existing Development -PackageRoot or matching editor -EngineRoot.'
}

$start = [DateTime]::UtcNow
$deadline = $start.AddSeconds($TimeoutSeconds)
$folder = Join-Path $root ('Saved\Checks\PartyStress-' + $start.ToString('yyyyMMdd-HHmmss-fff'))
New-Item -Path $folder -ItemType Directory | Out-Null
$children = [Collections.Generic.List[object]]::new()
$failure = 'LASTWATCH STRESS FAIL|Lastwatch rejected an incomplete world update|Lastwatch could not encode a valid snapshot|Fatal error:|Assertion failed:|Ensure condition failed:'
$gate = [Threading.Mutex]::new($false,"Local\LastwatchLoopback_$Port")
$locked = $false

function Start-StressParticipant([string]$Role) {
    $base = Join-Path $folder $Role
    $work = Join-Path $base 'Work'
    $profilePath = Join-Path $base 'Profile'
    New-Item -Path $work,$profilePath -ItemType Directory -Force | Out-Null
    $log = Join-Path $base 'engine.log'
    $flags = $prefix + @('-WatchRoomProbe','-WatchNetProbe','-WatchSeededNet',"-WatchPartyStress=$Players",
        "-WatchStressTimeout=$($TimeoutSeconds-15)",'-NoSteam','-NoMessaging','-MULTIHOME=127.0.0.1',
        "-WatchPort=$Port","-PktLag=$LagMs","-PktLoss=$LossPercent",'-nullrhi','-NoSound','-NoSplash',
        '-unattended','-NoP4','-NoLiveCoding','-NoLoadingScreen','-NoPause','-NoStartupMovies',
        '-NoShaderCompile','-NoCrashDialog','-UTCLogTimes','-ForceLogFlush','-NoSync',
        '-LogCmds="LogNet Log"','-ExecCmds="t.MaxFPS 40"',('-UserDir="' + $profilePath.Replace('\','/') + '/"'),
        ('-abslog="' + $log + '"'))
    if ($Role -eq 'Listen') {
        if ($children.Count -gt 0) { throw 'Only one listener is allowed in this run.' }
        $flags += '-WatchRoomHost'
    }
    if ($Role -eq 'Replacement') { $flags += '-WatchStressReturn' }
    $process = Start-Process -FilePath $app -ArgumentList $flags -WorkingDirectory $work -WindowStyle Hidden -PassThru
    $item = [pscustomobject]@{ Role=$Role; Process=$process; Log=$log; Length=-1; Events='' }
    $children.Add($item)
    return $item
}

function Update-StressEvidence {
    foreach ($item in $children) {
        if (!(Test-Path -LiteralPath $item.Log)) { continue }
        $size = (Get-Item -LiteralPath $item.Log).Length
        if ($size -eq $item.Length) { continue }
        $item.Length = $size
        $events = Select-String -LiteralPath $item.Log -Pattern "$failure|LASTWATCH STRESS|Lastwatch party host ready|LASTWATCH started seed|IpNetDriver listening|Created socket for bind address"
        $item.Events = ($events.Line -join [Environment]::NewLine)
        $issue = $events | Where-Object Line -Match $failure | Select-Object -First 1
        if ($issue) { throw "Failure in $($item.Role) at $($item.Log) $($issue.Line)" }
        if ($item.Role -ne 'Listen' -and $item.Events -match 'IpNetDriver listening on port') {
            throw "Unexpected listener in $($item.Role)."
        }
    }
}

function Wait-StressMarker($Participant,[string]$Pattern) {
    while ([DateTime]::UtcNow -lt $deadline) {
        Update-StressEvidence
        if ($Participant.Events -match $Pattern) { return }
        if ($Participant.Process.HasExited) { break }
        Start-Sleep -Milliseconds 450
    }
    throw "Missing '$Pattern' from $($Participant.Role). See $($Participant.Log)"
}

function Read-StressMarker($Participant,[string]$Name) {
    $hits = @($Participant.Events -split '\r?\n' | Where-Object { $_ -match "LASTWATCH STRESS $Name " })
    if ($hits.Count -ne 1) { throw "Expected one $Name from $($Participant.Role), found $($hits.Count)." }
    $values = [ordered]@{ role=$Participant.Role; processId=$Participant.Process.Id }
    foreach ($pair in [regex]::Matches($hits[0],'(?<key>\w+)=(?<value>-?\d+)')) {
        $values[$pair.Groups['key'].Value] = [long]$pair.Groups['value'].Value
    }
    return [pscustomobject]$values
}

try {
    # A named in-session guard also covers the time before UE finishes boot.
    # The local UDP table catches another app or another probe already bound
    # to our port. No sockets, discovery requests or firewall changes here.
    try { $locked = $gate.WaitOne(0) } catch [Threading.AbandonedMutexException] { $locked=$true }
    if (!$locked) { throw "Another local test owns port $Port. Choose a distinct -Port." }
    $bound = [Net.NetworkInformation.IPGlobalProperties]::GetIPGlobalProperties().GetActiveUdpListeners()
    if ($bound.Port -contains $Port) { throw "UDP port $Port is already in use. Choose a distinct -Port." }
    Write-Host "Party stress in $folder with $Players participants on 127.0.0.1 port $Port"
    $listener = Start-StressParticipant 'Listen'
    Wait-StressMarker $listener "Created socket for bind address: 127\.0\.0\.1:$Port\b"
    Wait-StressMarker $listener "IpNetDriver listening on port $Port\b"
    Wait-StressMarker $listener 'LASTWATCH started seed [1-9]\d* story 0'
    Wait-StressMarker $listener 'Lastwatch party host ready'
    for ($first=1; $first -lt $Players; $first+=$JoinBurst) {
        $batch = @()
        for ($i=$first; $i -lt [Math]::Min($first+$JoinBurst,$Players); ++$i) {
            $batch += Start-StressParticipant "Peer$i"
        }
        foreach ($item in $batch) { Wait-StressMarker $item 'LASTWATCH STRESS JOIN ' }
    }
    $firstRoster = @()
    foreach ($item in $children) {
        Wait-StressMarker $item 'LASTWATCH STRESS FULL '
        $join = Read-StressMarker $item 'JOIN'
        $firstRoster += $join
        if ($join.target -ne $Players -or $join.returning -ne 0 -or $join.seed -le 0) {
            throw "Invalid initial roster in $($item.Log)"
        }
    }
    $expected = (0..($Players-1)) -join ','
    if ((($firstRoster.slot | Sort-Object) -join ',') -ne $expected) { throw 'Incorrect initial owner assignments.' }
    $guest = $firstRoster | Where-Object slot -eq 1
    $leaving = $children | Where-Object Role -eq $guest.role
    Wait-StressMarker $leaving 'LASTWATCH STRESS LEAVE slot=1 '
    # Keep the seat empty until *every* surviving observer has acknowledged
    # the missing slot. Process launch order never decides who owns slot 1.
    foreach ($item in $children) {
        if ($item.Role -ne $guest.role) { Wait-StressMarker $item 'LASTWATCH STRESS VACANT ' }
    }
    if (!$leaving.Process.WaitForExit(30000) -or $leaving.Process.ExitCode -ne 0) {
        throw 'Departing player did not close cleanly.'
    }
    $replacement = Start-StressParticipant 'Replacement'
    Wait-StressMarker $replacement 'LASTWATCH STRESS CLEAN slot=1 ammo=12 charges=0 chart=0'
    $roster = $firstRoster + @(Read-StressMarker $replacement 'JOIN')
    $results = @()
    foreach ($item in $children) {
        if ($item.Role -eq $guest.role) { continue }
        Wait-StressMarker $item 'LASTWATCH STRESS PASS '
        $result = Read-StressMarker $item 'PASS'
        $owner = $roster | Where-Object role -eq $item.Role
        if ($result.slot -ne $owner.slot -or $result.seed -ne $firstRoster[0].seed -or
            $result.roster -ne $Players -or $result.shots -ne 2*$Players -or $result.wood -ne 6 -or
            $result.ui -ne 1 -or $result.checks -lt 6 -or $result.maxBytes -lt 1 -or $result.maxBytes -gt 1100) {
            throw "Invalid final state in $($item.Log)"
        }
        $results += $result
    }
    foreach ($item in $children) {
        if (!$item.Process.WaitForExit(45000) -or $item.Process.ExitCode -ne 0) {
            throw "$($item.Role) did not exit cleanly."
        }
    }
    Update-StressEvidence
    if ((($results.slot | Sort-Object) -join ',') -ne $expected -or ($results.positions | Sort-Object -Unique).Count -ne 1) {
        throw 'The final slot assignments or quantized positions disagreed.'
    }
    $supported = @($roster | Where-Object emulation -eq 1)
    if ($supported.Count -eq $roster.Count) {
        foreach ($member in $supported) {
            if ($member.lag -ne $LagMs -or $member.loss -ne $LossPercent) {
                throw "UE did not apply the requested emulation on $($member.role)."
            }
        }
    } elseif ($supported.Count -gt 0) { throw 'Mixed network emulation support.' }
    else { Write-Warning 'UE lacks packet emulation in this build. Only the unmodified loopback run was verified.' }
    $evidence = [ordered]@{
        result='PASS'; mode=$mode; started=$start.ToString('o'); completed=[DateTime]::UtcNow.ToString('o')
        transport='Unreal IP loopback'; address='127.0.0.1'; port=$Port; steam=$false; players=$Players
        burst=$JoinBurst; departed=$guest.role; replacement='Replacement'; vacatedSlot=1
        requestedLagMs=$LagMs; requestedLossPercent=$LossPercent; emulationSupported=($supported.Count -gt 0)
        checks=@('unique ownership','owner play menu state','distinct look vectors','overlapping moves',
            'one harvest','personal chart','vacancy observed by all survivors','fresh replacement slot',
            'retained inventory','shot sequence after rejoin','matching final positions','packet round trips')
        joins=$roster; final=$results
    }
    $evidence | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath (Join-Path $folder 'evidence.json') -Encoding utf8
    Write-Output "PASS  $Players owners, $($guest.role) replaced in slot 1, $($results[0].shots) retained shots"
}
catch {
    $_.Exception.Message | Set-Content -LiteralPath (Join-Path $folder 'failure.txt') -Encoding utf8
    throw
}
finally {
    foreach ($item in $children) {
        # The application has its own soft deadline. Stop only a participant
        # launched by this invocation if the test fails before orderly exit.
        if (!$item.Process.HasExited -and !$item.Process.WaitForExit(3000)) {
            $item.Process.Kill()
            $null = $item.Process.WaitForExit(10000)
        }
        $item.Process.Dispose()
    }
    if ($locked) { $gate.ReleaseMutex() }
    $gate.Dispose()
}
