#requires -Version 7.0
# Negative compatibility check for two already-packaged Development builds.
# Exercise normal engine version negotiation. Never override network versions.
[CmdletBinding()]
param(
    [Parameter(Mandatory)][Alias('HostPackage')][string]$HostPackageRoot,
    [Parameter(Mandatory)][Alias('ClientPackage')][string]$ClientPackageRoot,
    [ValidateRange(10000,29999)][int]$Port = 18865,
    [ValidateRange(60,420)][int]$TimeoutSeconds = 120
)
$ErrorActionPreference = 'Stop'

function Get-FenceExecutable([string]$PackageRoot) {
    $resolved = (Resolve-Path -LiteralPath $PackageRoot).Path
    $binary = Join-Path $resolved 'Lastwatch\Binaries\Win64\Lastwatch.exe'
    if (!(Test-Path -LiteralPath $binary -PathType Leaf) -or
        !(Test-Path -LiteralPath (Join-Path $resolved 'Lastwatch\Content\Paks') -PathType Container)) {
        throw "Expected a packaged Windows development build under $resolved"
    }
    return $binary
}

$listenerExe = Get-FenceExecutable $HostPackageRoot
$clientExe = Get-FenceExecutable $ClientPackageRoot
if ($listenerExe -eq $clientExe) { throw 'Supply two distinct packages.' }
$start = [DateTime]::UtcNow
$deadline = $start.AddSeconds($TimeoutSeconds)
$root = Split-Path -Parent $PSScriptRoot
$folder = Join-Path $root ('Saved\Checks\VersionFence-' + $start.ToString('yyyyMMdd-HHmmss-fff'))
New-Item -ItemType Directory -Path $folder | Out-Null
$children = [Collections.Generic.List[object]]::new()
$gate = [Threading.Mutex]::new($false,"Local\LastwatchLoopback_$Port")
$locked = $false
$failure = 'Lastwatch joined slot [1-9]|Lastwatch party client ready|Lastwatch first person ready\. Slot [1-9]|Lastwatch rejected an incomplete world update|Lastwatch could not encode a valid snapshot|Fatal error:|Assertion failed:|Ensure condition failed:'
$target = "127\.0\.0\.1:$Port\b"

function Start-FenceParticipant([string]$Role,[string]$Executable,[int]$Lifetime) {
    $dir = Join-Path $folder $Role
    $work = Join-Path $dir 'Work'
    $userDir = Join-Path $dir 'Profile'
    New-Item -ItemType Directory -Path $work,$userDir -Force | Out-Null
    $log = Join-Path $dir 'engine.log'
    $flags = @('-NoSteam','-NoMessaging','-MULTIHOME=127.0.0.1','-WatchRoomProbe','-WatchSeededNet',
        "-WatchPort=$Port",'-nullrhi','-NoSound','-NoSplash','-unattended','-NoP4','-NoLiveCoding',
        '-NoLoadingScreen','-NoStartupMovies','-NoPause','-NoShaderCompile','-NoCrashDialog',
        '-UTCLogTimes','-ForceLogFlush','-NoSync','-LogCmds="LogNet Log,LogHandshake Log,LogNetVersion Log"',
        '-ExecCmds="t.MaxFPS 40"',"-SECONDS=$Lifetime",('-UserDir="' + $userDir.Replace('\','/') + '/"'),
        ('-abslog="' + $log + '"'))
    if ($Role -eq 'Listen') {
        if ($children.Count) { throw 'A listener is already running in this check.' }
        $flags += '-WatchRoomHost'
    }
    $process = Start-Process -FilePath $Executable -ArgumentList $flags -WorkingDirectory $work -WindowStyle Hidden -PassThru
    $item = [pscustomobject]@{ role=$Role; process=$process; log=$log; size=-1; text='' }
    $children.Add($item)
    return $item
}

function Read-FenceLogs {
    foreach ($item in $children) {
        if (!(Test-Path -LiteralPath $item.log)) { continue }
        $size = (Get-Item -LiteralPath $item.log).Length
        if ($item.size -eq $size) { continue }
        $item.size = $size
        $item.text = [string](Get-Content -Raw -LiteralPath $item.log)
        if ($item.text -match $failure) { throw "Unexpected admission or engine failure in $($item.role) log: $($Matches[0])" }
        if ($item.role -eq 'Peer' -and $item.text -match 'IpNetDriver listening on port|Lastwatch party host ready') {
            throw 'Client unexpectedly opened a listener.'
        }
        foreach ($bind in [regex]::Matches($item.text,'Created socket for bind address: (\S+)')) {
            if ($bind.Groups[1].Value -notmatch '^127\.0\.0\.1:\d+$') { throw "Unexpected bind in $($item.role) log." }
        }
    }
}

function Wait-FenceEvidence($Item,[string]$Pattern) {
    do {
        Read-FenceLogs
        if ($Item.text -match $Pattern) { return }
        if ($Item.process.HasExited) { break }
        Start-Sleep -Milliseconds 350
    } while ([DateTime]::UtcNow -lt $deadline)
    throw "Missing '$Pattern' in $($Item.log)"
}

function Get-FenceVersion($Item) {
    $pattern = 'LogNetVersion: Lastwatch ([^,\s]+), NetCL: [^\r\n]*\(Checksum: (\d+)\)'
    $lines = [regex]::Matches($Item.text,$pattern)
    if (!$lines.Count) { throw "No negotiated build version in $($Item.log)" }
    $version = $lines[0].Groups[1].Value
    $checksum = $lines[0].Groups[2].Value
    foreach ($line in $lines) {
        if ($line.Groups[1].Value -ne $version -or $line.Groups[2].Value -ne $checksum) {
            throw "Conflicting network versions in $($Item.log)"
        }
    }
    return [pscustomobject]@{ project=$version; checksum=[long]$checksum; processId=$Item.process.Id }
}

try {
    try { $locked = $gate.WaitOne(0) } catch [Threading.AbandonedMutexException] { $locked=$true }
    if (!$locked) { throw "Another local test owns port $Port. Use a different port." }
    $bound = [Net.NetworkInformation.IPGlobalProperties]::GetIPGlobalProperties().GetActiveUdpListeners()
    if ($bound.Port -contains $Port) { throw "UDP port $Port is already occupied." }
    Write-Host "Version fence in $folder on 127.0.0.1 port $Port"
    # -SECONDS gives each engine a normal exit path even when no slot is ever
    # created. Keep the host alive beyond the client's negotiation and teardown.
    $listener = Start-FenceParticipant 'Listen' $listenerExe 35
    Wait-FenceEvidence $listener "Created socket for bind address: $target"
    Wait-FenceEvidence $listener "IpNetDriver listening on port $Port\b"
    Wait-FenceEvidence $listener 'Lastwatch joined slot 0\. Roster 1\.'
    Wait-FenceEvidence $listener 'Lastwatch party host ready'
    if ($listener.process.HasExited) { throw 'Host exited before the challenge.' }
    $peer = Start-FenceParticipant 'Peer' $clientExe 9
    Wait-FenceEvidence $peer "LogNet: Browse: $target"
    Wait-FenceEvidence $peer 'Created socket for bind address: 127\.0\.0\.1:0\b'
    Wait-FenceEvidence $peer 'LogNet: Error: Server is incompatible with the local version of the game: RemoteNetworkVersion='
    Wait-FenceEvidence $peer "UNetConnection::Close: .+RemoteAddr: $target"
    Wait-FenceEvidence $peer 'Lastwatch returned to the title for a version mismatch\.'
    foreach ($item in @($peer,$listener)) {
        $remaining = [int][Math]::Max(0.0,($deadline-[DateTime]::UtcNow).TotalMilliseconds)
        if (!$item.process.WaitForExit($remaining) -or $item.process.ExitCode -ne 0) {
            throw "$($item.role) did not exit normally. See $($item.log)"
        }
    }
    Read-FenceLogs
    $serverVersion = Get-FenceVersion $listener
    $clientVersion = Get-FenceVersion $peer
    $local = $serverVersion.checksum
    $remote = $clientVersion.checksum
    if ($serverVersion.project -eq $clientVersion.project -or $local -eq $remote) {
        throw 'The builds must have distinct project versions and network checksums.'
    }
    # UE can reject at the stateless handshake when enforcement is on, or at
    # NMT_Hello. A CheckVersion diagnostic alone does not prove rejection.
    $control = "NotifyControlMessage: Client .+ connecting with invalid version\. LocalNetworkVersion: $local, RemoteNetworkVersion: $remote\b"
    $stateless = "CheckVersion: Incompatible version\..+bValidNetVersion: 0, GHandshakeEnforceNetworkCLVersion: 1,.+RemoteNetworkVersion: $remote, LocalNetworkVersion: $local\b"
    if ($listener.text -match $control) { $stage = 'NMT_Hello' }
    elseif ($listener.text -match $stateless) { $stage = 'Stateless handshake' }
    else { throw 'Server never rejected the client checksum.' }
    $mismatch = [regex]::Match($peer.text,"LogNet: Error: Server is incompatible with the local version of the game: RemoteNetworkVersion=$local vs LocalNetworkVersion=$remote\b")
    if (!$mismatch.Success -or $peer.text.Substring($mismatch.Index) -notmatch "UNetConnection::Close: .+RemoteAddr: $target") {
        throw 'Missing a matching client-side incompatibility response followed by closure of this connection.'
    }
    if ($peer.text -match "LogLoad: LoadMap: $target|Join succeeded|Welcomed by server") {
        throw 'The client reached the server before the version rejection.'
    }
    $evidence = [ordered]@{
        result='PASS'; started=$start.ToString('o'); completed=[DateTime]::UtcNow.ToString('o')
        address='127.0.0.1'; port=$Port; steam=$false; transport='Unreal IP loopback'
        server=$serverVersion; client=$clientVersion; rejectedAt=$stage
        clientMismatchReceived=$true; clientConnectionClosed=$true; guestSlotsGranted=0; titleExplained=$true
    }
    $evidence | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath (Join-Path $folder 'evidence.json') -Encoding utf8
    Write-Output "PASS  host $($serverVersion.project) rejected client $($clientVersion.project) at $stage, client disconnected before slot assignment."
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
