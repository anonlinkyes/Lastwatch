# Launch or verify this project using an existing official UE5 installation.
[CmdletBinding()]
param(
    [ValidateSet('Check','Build','Test','NetTest','NetMotion','Controls','Visual','Menu','Motion','Pacing','Survival','Play','Host','Join','Editor')]
    [string]$Task = 'Check',
    [string]$EngineRoot,
    [string]$Address = '127.0.0.1',
    [ValidateRange(1,65535)][int]$Port = 7777,
    [ValidateRange(1,64)][int]$Jobs = 3,
    [switch]$Uneven,
    [ValidateRange(0,20)][int]$LossPct = 0,
    [ValidateRange(0,100)][int]$LatencyMs = 0
)

$ErrorActionPreference = 'Stop'
if ($Uneven -and $Task -ne 'Pacing') { throw 'Use -Uneven with Pacing.' }
if (($LossPct -or $LatencyMs) -and $Task -ne 'NetMotion') { throw 'Use simulated network conditions with NetMotion.' }
$project = Join-Path $PSScriptRoot 'Lastwatch.uproject'
$descriptor = Get-Content -Raw -LiteralPath $project | ConvertFrom-Json
$wanted = "UE_$($descriptor.EngineAssociation)"
$paths = @()
if ($EngineRoot) {
    $paths = @($EngineRoot)
} else {
    $manifest = Join-Path $env:ProgramData 'Epic\UnrealEngineLauncher\LauncherInstalled.dat'
    if (Test-Path -LiteralPath $manifest) {
        $installed = (Get-Content -Raw -LiteralPath $manifest | ConvertFrom-Json).InstallationList
        $paths += @($installed | Where-Object AppName -eq $wanted | ForEach-Object InstallLocation)
        $paths += @($installed | Where-Object AppName -like 'UE_5.*' | Sort-Object AppName -Descending | ForEach-Object InstallLocation)
    }
    $paths += @((Join-Path $HOME "Epic Games\$wanted"),(Join-Path $env:ProgramFiles "Epic Games\$wanted"), "C:\$wanted")
    foreach ($base in @((Join-Path $HOME 'Epic Games'),(Join-Path $env:ProgramFiles 'Epic Games'),'C:\Epic Games','C:\')) {
        $paths += @(Get-ChildItem -LiteralPath $base -Filter 'UE_5.*' -Directory -ErrorAction SilentlyContinue |
            Sort-Object Name -Descending | ForEach-Object FullName)
    }
}
$engine = $paths | Where-Object {
    (Test-Path -LiteralPath (Join-Path $_ 'Engine\Build\BatchFiles\Build.bat')) -and
    (Test-Path -LiteralPath (Join-Path $_ 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe')) -and
    (Test-Path -LiteralPath (Join-Path $_ 'Engine\Binaries\Win64\UnrealEditor.exe')) -and
    (Test-Path -LiteralPath (Join-Path $_ 'Engine\Build\Build.version'))
} | Select-Object -First 1

if (!$engine) {
    if ($Task -eq 'Check') {
        Write-Output 'Unreal Engine 5 is not ready. Once installed, run Check again or pass -EngineRoot with the UE folder.'
        return
    }
    throw 'No completed Unreal Engine 5 installation found. Supply -EngineRoot C:\path\to\UE_5.x if necessary.'
}
$engine = (Resolve-Path -LiteralPath $engine).Path
$version = Get-Content -Raw -LiteralPath (Join-Path $engine 'Engine\Build\Build.version') | ConvertFrom-Json
if ($version.MajorVersion -ne 5) { throw 'Use a 5.x Unreal Engine installation.' }
Write-Output "Unreal $($version.MajorVersion).$($version.MinorVersion).$($version.PatchVersion) at $engine"
$editor = Join-Path $engine 'Engine\Binaries\Win64\UnrealEditor.exe'
$cmdEditor = Join-Path $engine 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
$build = Join-Path $engine 'Engine\Build\BatchFiles\Build.bat'
$module = Join-Path $PSScriptRoot 'Binaries\Win64\UnrealEditor-Lastwatch.dll'

if ($Task -eq 'Check') {
    Write-Output "Editor module on disk = $(Test-Path -LiteralPath $module)"
    return
}

# Ask UBT to check timestamps even for incremental runs. The command never fetches an engine.
& $build LastwatchEditor Win64 Development "-Project=$project" -WaitMutex -NoHotReloadFromIDE "-MaxParallelActions=$Jobs" -NoUBA
if ($LASTEXITCODE -ne 0 -or !(Test-Path -LiteralPath $module)) {
    throw "LastwatchEditor did not build successfully. UnrealBuildTool exit $LASTEXITCODE."
}
if ($Task -eq 'Build') { return }

$quotedProject = '"' + $project + '"'
if ($Task -in @('Play','Host','Join','Editor')) {
    $options = @($quotedProject)
    if ($Task -eq 'Host') { $options += @('/Engine/Maps/Entry?listen',"-port=$Port",'-NoSteam') }
    if ($Task -eq 'Join') {
        $ip = $null
        if (![System.Net.IPAddress]::TryParse($Address,[ref]$ip) -or $ip.AddressFamily -ne [System.Net.Sockets.AddressFamily]::InterNetwork) {
            throw 'Provide a host IPv4 address with -Address.'
        }
        $options += "$($ip.IPAddressToString):$Port"
        $options += '-NoSteam'
    }
    if ($Task -ne 'Editor') {
        $options += @('-game','-windowed','-ResX=1440','-ResY=810','-NoSplash','-NoLiveCoding')
    }
    Start-Process -FilePath $editor -WorkingDirectory $PSScriptRoot -ArgumentList $options
    return
}

$logs = Join-Path $PSScriptRoot ('Saved\Checks\' + (Get-Date -Format 'yyyyMMdd-HHmmss-fff'))
New-Item -ItemType Directory -Path $logs -Force | Out-Null
Write-Output "Test reports at $logs"
$flags = @('-game','-nullrhi','-nosound','-nosplash','-unattended','-nop4','-NoLiveCoding','-NoSteam','-NoLoadingScreen','-NoPause','-NoShaderCompile','-NoCrashDialog','-NoLogTimes','-ForceLogFlush','-NoSync','-LogCmds="LogNet Log"','-ExecCmds="t.MaxFPS 60"')
function Start-WatchEngineCheck([string]$role,[string[]]$options) {
    $log = Join-Path $logs "$role.log"
    $params = @($quotedProject) + $options + $flags + @("-abslog=""$log""")
    Start-Process -FilePath $cmdEditor -WindowStyle Hidden -WorkingDirectory $PSScriptRoot -ArgumentList $params -PassThru
}
function Wait-WatchMarker([System.Diagnostics.Process]$proc,[string]$role,[string]$pattern,[int]$limit) {
    $log = Join-Path $logs "$role.log"
    $stop = (Get-Date).AddSeconds($limit)
    while ((Get-Date) -lt $stop) {
        if ((Test-Path -LiteralPath $log) -and (Select-String -LiteralPath $log -Pattern $pattern -Quiet)) { return }
        if ($proc.HasExited) { break }
        Start-Sleep -Milliseconds 700
    }
    if (Test-Path -LiteralPath $log) { Get-Content -LiteralPath $log -Tail 30 | Write-Host }
    throw "Missing $role result '$pattern'. See $log"
}

$children = @()
try {
    if ($Task -in @('Motion','Pacing','Survival')) {
        $flags = @($flags | Where-Object { $_ -notlike '-ExecCmds=*' -and $_ -notin @('-nullrhi','-NoShaderCompile') })
        $flags += @('-RenderOffScreen','-windowed','-ForceRes','-NoStartupMovies','-corelimit=12')
        if ($Task -ne 'Pacing') { $flags += '-ExecCmds="t.MaxFPS 60"' }
        if ($Task -eq 'Motion') {
            $flags += @('-ResX=960','-ResY=540','-WatchMotionStudy','-AllPoses')
            $marker = 'LASTWATCH STUDY finished'
        } elseif ($Task -eq 'Pacing') {
            if ($Uneven) { $flags += '-WatchUneven' }
            $flags += @('-ResX=1920','-ResY=1080','-NoVSync','-WatchPacing','-WatchSeedStress',
                '-ExecCmds="t.MaxFPS 0,r.VSync 0,r.ScreenPercentage 100,r.SecondaryScreenPercentage.GameViewport 100,r.DynamicRes.OperationMode 0"')
            $marker = 'LASTWATCH PACING PASS'
        } else {
            $flags += @('-ResX=1920','-ResY=1080','-WatchSurvival','-WatchTitle')
            $marker = 'LASTWATCH SURVIVAL PASS'
        }
        $probe = Start-WatchEngineCheck $Task @()
        $children += $probe
        if (!$probe.WaitForExit(360000)) { throw "Timed out waiting for $Task." }
        Wait-WatchMarker $probe $Task $marker 1
        $log = Join-Path $logs "$Task.log"
        if ($probe.ExitCode -or (Select-String -LiteralPath $log -Pattern ': Error:|Fatal error:|Ensure condition failed' -Quiet)) {
            throw "Runtime error in $log"
        }
        (Select-String -LiteralPath $log -Pattern $marker).Line
        if ($Task -eq 'Motion') {
            Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'Saved\Screenshots\Motion') -Destination (Join-Path $logs 'Poses') -Recurse
        }
    } elseif ($Task -in @('Controls','Visual','Menu')) {
        if ($Task -in @('Visual','Menu')) {
            $flags = @($flags | Where-Object { $_ -notlike '-ExecCmds=*' -and $_ -notin @('-nullrhi','-NoShaderCompile') })
            $flags += @('-RenderOffScreen','-windowed','-ResX=1920','-ResY=1080','-ForceRes','-NoStartupMovies',
                '-corelimit=12','-ini:Engine:[DevOptions.Shaders]:PercentageUnusedShaderCompilingThreads=60',
                '-ExecCmds="t.MaxFPS 60"')
        }
        $latestStart = Get-Date
        $probeFlag = if ($Task -eq 'Menu') { '-WatchTitle' } else { '-WatchControls' }
        $probe = Start-WatchEngineCheck $Task @($probeFlag)
        $children += $probe
        if (!$probe.WaitForExit(900000)) { throw "Timed out waiting for $Task." }
        if ($Task -eq 'Menu') { Wait-WatchMarker $probe $Task 'LASTWATCH MENU PASS' 1 }
        else { Wait-WatchMarker $probe $Task 'LASTWATCH CONTROLS PASS' 1 }
        if ($probe.ExitCode -ne 0) { throw 'Control check did not exit cleanly.' }
        if (Select-String -LiteralPath (Join-Path $logs "$Task.log") -Pattern ': Error:|Fatal error:|Ensure condition failed' -Quiet) {
            throw "Runtime error in $logs\$Task.log"
        }
        if ($Task -in @('Visual','Menu')) {
            $frames = if ($Task -eq 'Menu') { 'Menu','Options','Keybinds','Escape' } else { 'Day','Pip','Night','Raising','Sight','Firing','Reloading' }
            foreach ($name in $frames) {
                $picture = Get-Item -LiteralPath (Join-Path $PSScriptRoot "Saved\Screenshots\Watch\$name.png")
                if ($picture.LastWriteTime -lt $latestStart -or !$picture.Length) { throw "Missing updated $name frame." }
                Write-Output $picture.FullName
            }
        }
        if ($Task -eq 'Menu') { Write-Output 'PASS  Menu, settings, offline join and host, solo, Escape and resume' }
        else { Write-Output 'PASS  Mouse look, movement, interaction, Pip bond, Guard, night, aim, fire and reload' }
    } elseif ($Task -eq 'Test') {
        $flags = @($flags | Where-Object { $_ -notlike '-ExecCmds=*' })
        $check = Start-WatchEngineCheck 'Automation' @('-ExecCmds="Automation RunTests Lastwatch.Gameplay;SoftQuit"',"-ReportExportPath=""$logs\Report""")
        $children += $check
        if (!$check.WaitForExit(480000)) { throw 'Automation timed out. See Automation.log in the test report folder.' }
        $report = Join-Path $logs 'Report\index.json'
        if (!(Test-Path -LiteralPath $report)) { throw "No Unreal Automation results in $report" }
        $result = Get-Content -LiteralPath $report -Raw | ConvertFrom-Json
        $result.tests | Select-Object testDisplayName,state | Format-Table
        $passed = [int]$result.succeeded + [int]$result.succeededWithWarnings
        if ($check.ExitCode -ne 0 -or $result.failed -or $result.notRun -or $result.tests.Count -lt 16 -or $passed -ne $result.tests.Count) {
            throw "Unreal Automation did not pass. See $report"
        }
        Write-Output "PASS  $($result.tests.Count) Unreal gameplay checks"
    } elseif ($Task -in @('NetTest','NetMotion')) {
        $marker = 'LASTWATCH NETWORK PASS'
        if ($Task -eq 'NetMotion') {
            $marker = 'LASTWATCH NET MOTION PASS'
            $flags = @($flags | Where-Object { $_ -notlike '-ExecCmds=*' -and $_ -notin @('-nullrhi','-NoShaderCompile') })
            $flags += @('-WatchNetMotion','-RenderOffScreen','-windowed','-ForceRes','-ResX=960','-ResY=540',
                '-NoVSync','-NoStartupMovies','-corelimit=8','-ExecCmds="t.MaxFPS 144,r.VSync 0"',
                "-PktLoss=$LossPct","-PktLag=$LatencyMs")
        }
        if ($Port -lt 10000 -or $Port -gt 29999) { $Port = 17777 }
        $serverProc = Start-WatchEngineCheck 'Listen' @('-WatchRoomProbe','-WatchRoomHost','-WatchNetProbe','-MULTIHOME=127.0.0.1',"-WatchPort=$Port")
        $children += $serverProc
        Wait-WatchMarker $serverProc 'Listen' 'Lastwatch first person ready' 300
        Wait-WatchMarker $serverProc 'Listen' "IpNetDriver listening on port $Port\b" 30
        $peer = Start-WatchEngineCheck 'Peer' @('-WatchRoomProbe',"-WatchPort=$Port",'-WatchNetProbe','-MULTIHOME=127.0.0.1')
        $children += $peer
        Wait-WatchMarker $peer 'Peer' "$marker slot=1" 240
        Wait-WatchMarker $serverProc 'Listen' "$marker slot=0" 30
        foreach ($instance in $children) {
            if (!$instance.WaitForExit(45000) -or $instance.ExitCode -ne 0) { throw 'Network probe did not exit cleanly.' }
        }
        if ($Task -eq 'NetMotion') {
            foreach ($roleName in 'Listen','Peer') {
                $file = Join-Path $logs "$roleName.log"
                if (($LossPct -and !(Select-String -LiteralPath $file -Pattern "PktLoss set to $LossPct\b" -Quiet)) -or
                    ($LatencyMs -and !(Select-String -LiteralPath $file -Pattern "PktLag set to $LatencyMs\b" -Quiet))) {
                    throw "$roleName did not confirm simulated packet settings."
                }
                (Select-String -LiteralPath $file -Pattern $marker).Line
            }
        } else {
            Write-Output 'PASS  Listen server, client RPCs, shared harvest, Pip bond, Scout charges, vote and replicated combat'
        }
    }
} finally {
    foreach ($child in $children) {
        if (!$child.HasExited -and !$child.WaitForExit(6000)) {
            # Limit teardown to the specific headless process started by this check.
            $child.Kill()
            $child.WaitForExit(10000) | Out-Null
        }
        $child.Dispose()
    }
}
