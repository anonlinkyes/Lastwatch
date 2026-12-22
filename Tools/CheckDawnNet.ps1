#requires -Version 7.0
# Exercise the same owner RPCs as a player on an isolated loopback listen
# server. Requires a Development build with WITH_DEV_AUTOMATION_TESTS.
[CmdletBinding()]
param(
    [ValidateRange(10000,29999)] [int]$Port = 18863,
    [string]$EngineRoot,
    [string]$PackageRoot,
    [ValidateRange(100,900)] [int]$TimeoutSeconds = 300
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
            $list = (Get-Content -Raw -LiteralPath $manifest | ConvertFrom-Json).InstallationList
            $candidates += @($list | Where-Object AppName -eq "UE_$version" | ForEach-Object InstallLocation)
        }
        $candidates += @((Join-Path $HOME "Epic Games\UE_$version"),(Join-Path $env:ProgramFiles "Epic Games\UE_$version"))
    }
    $app = $candidates | ForEach-Object { Join-Path $_ 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe' } |
        Where-Object { Test-Path -LiteralPath $_ -PathType Leaf } | Select-Object -First 1
    $prefix = @('"' + $project + '"') + @('-game')
}
if (!$app -or !(Test-Path -LiteralPath $app -PathType Leaf)) {
    throw 'No existing executable. Supply -EngineRoot for an editor or -PackageRoot for a Development package.'
}

$start = [DateTime]::UtcNow
$folder = Join-Path $root ('Saved\Checks\DawnNet-' + $start.ToString('yyyyMMdd-HHmmss-fff'))
New-Item -ItemType Directory -Path $folder -Force | Out-Null
Write-Host "Loopback check in $folder"
$children = [Collections.Generic.List[object]]::new()
$failure = 'LASTWATCH DAWN FAIL|Lastwatch rejected an incomplete world update|Lastwatch could not encode a valid snapshot|Fatal error:|Assertion failed:|Ensure condition failed:'

function Start-DawnParticipant([string]$Role) {
    $local = Join-Path $folder $Role
    $work = Join-Path $local 'Work'
    $user = Join-Path $local 'Profile'
    New-Item -Path $work,$user -ItemType Directory -Force | Out-Null
    $log = Join-Path $local 'engine.log'
    $flags = $prefix + @('-WatchRoomProbe','-WatchNetProbe','-WatchSeededNet',
        '-NoSteam','-NoMessaging','-MULTIHOME=127.0.0.1',"-WatchPort=$Port",'-nullrhi','-NoSound',
        '-NoSplash','-unattended','-NoP4','-NoLiveCoding','-NoLoadingScreen','-NoPause','-NoStartupMovies',
        '-NoShaderCompile','-NoCrashDialog','-UTCLogTimes','-ForceLogFlush','-NoSync',
        '-LogCmds="LogNet Log"','-ExecCmds="t.MaxFPS 60"',('-UserDir="' + $user.Replace('\','/') + '/"'),
        ('-abslog="' + $log + '"'))
    if ($Role -eq 'Listen') { $flags += '-WatchRoomHost' }
    $process = Start-Process -FilePath $app -ArgumentList $flags -WorkingDirectory $work -WindowStyle Hidden -PassThru
    $item = [pscustomobject]@{ Role=$Role; Process=$process; Log=$log }
    $children.Add($item)
    return $item
}

function Wait-DawnEvidence($Item,[string]$Pattern) {
    $deadline = [DateTime]::UtcNow.AddSeconds($TimeoutSeconds)
    while ([DateTime]::UtcNow -lt $deadline) {
        foreach ($participant in $children) {
            if (Test-Path -LiteralPath $participant.Log) {
                $issue = Select-String -LiteralPath $participant.Log -Pattern $failure | Select-Object -First 1
                if ($issue) { throw "Failure from $($participant.Role) at $($participant.Log) $($issue.Line)" }
            }
        }
        if ((Test-Path -LiteralPath $Item.Log) -and (Select-String -LiteralPath $Item.Log -Pattern $Pattern -Quiet)) { return }
        if ($Item.Process.HasExited) { break }
        Start-Sleep -Milliseconds 650
    }
    throw "Missing marker '$Pattern' from $($Item.Role). See $($Item.Log)"
}

function Read-DawnResult($Item) {
    $pass = @(Select-String -LiteralPath $Item.Log -Pattern 'LASTWATCH DAWN PASS slot=')
    if ($pass.Count -ne 1 -or (Select-String -LiteralPath $Item.Log -Pattern $failure -Quiet)) {
        throw "Incomplete evidence in $($Item.Log)"
    }
    $fields = [ordered]@{ role=$Item.Role; processId=$Item.Process.Id }
    foreach ($pair in [regex]::Matches($pass[0].Line,'(?<key>\w+)=(?<value>\d+(?:\.\d+)?)')) {
        $fields[$pair.Groups['key'].Value] = $pair.Groups['value'].Value
    }
    if ([int]$fields.seed -le 0 -or [int]$fields.day -ne 2 -or [int]$fields.kills -lt 1 -or
        [int]$fields.shots -lt 2 -or [int]$fields.casts -lt 2 -or [int]$fields.chart -ne 5 -or
        [int]$fields.parts -ne 7 -or [double]$fields.core -le 0 -or [int]$fields.snapshots -lt 100 -or
        [int]$fields.maxBytes -lt 1 -or [int]$fields.maxBytes -gt 1100) {
        throw "Unexpected post-dawn state in $($Item.Log)"
    }
    return [pscustomobject]$fields
}

try {
    $server = Start-DawnParticipant 'Listen'
    Wait-DawnEvidence $server "IpNetDriver listening on port $Port\b"
    Wait-DawnEvidence $server 'LASTWATCH started seed [1-9]\d* story 0'
    $client = Start-DawnParticipant 'Peer'
    Wait-DawnEvidence $client 'LASTWATCH DAWN BEGIN slot=1'
    Wait-DawnEvidence $server 'LASTWATCH DAWN STEP slot=0'
    Wait-DawnEvidence $client 'LASTWATCH DAWN PASS slot=1'
    Wait-DawnEvidence $server 'LASTWATCH DAWN PASS slot=0'
    foreach ($item in $children) {
        if (!$item.Process.WaitForExit(45000) -or $item.Process.ExitCode -ne 0) { throw "$($item.Role) did not exit cleanly." }
    }
    $listen = Read-DawnResult $server
    $peer = Read-DawnResult $client
    foreach ($key in 'seed','day','shots','kills','casts','gun','parts','chart','charges','core') {
        if ($listen.$key -ne $peer.$key) { throw "Different $key at dawn. Host $($listen.$key), client $($peer.$key)." }
    }
    $evidence = [ordered]@{
        result='PASS'; mode=$mode; started=$start.ToString('o'); completed=[DateTime]::UtcNow.ToString('o')
        transport='Unreal IP loopback'; address='127.0.0.1'; port=$Port; steam=$false
        checks=@('two slots','harvest','fox bond and scout','pistol crafting','holster and magazine',
            'reload','rifle refit','personal chart','ward','fire spell hit','frost ammunition',
            'client kill','42 second night','first dawn','snapshot round trip','incomplete snapshot rejection')
        participants=@($listen,$peer)
    }
    $evidence | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath (Join-Path $folder 'evidence.json') -Encoding utf8
    Write-Output "PASS  seed $($peer.seed), day $($peer.day), $($peer.shots) shots, $($peer.kills) kills, $($peer.casts) casts, $($peer.snapshots) client snapshots"
}
catch {
    $_.Exception.Message | Set-Content -LiteralPath (Join-Path $folder 'failure.txt') -Encoding utf8
    throw
}
finally {
    foreach ($item in $children) {
        if (!$item.Process.HasExited -and !$item.Process.WaitForExit(2000)) {
            # Stop only this script's own hidden participant if a test failed.
            $item.Process.Kill()
            $null = $item.Process.WaitForExit(10000)
        }
        $item.Process.Dispose()
    }
}
