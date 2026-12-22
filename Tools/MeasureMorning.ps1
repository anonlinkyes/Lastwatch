#requires -Version 7.0
# Use an existing Development build. Both cases run serially without a desktop
# window or audio device. This script never builds, installs or changes drivers.
[CmdletBinding()]
param(
    [ValidateSet(1080,2160)] [int[]]$Height = @(1080,2160),
    [ValidateRange(2,4)] [int]$Scenes = 3,
    [ValidateRange(1,60)] [int]$Warmup = 3,
    [ValidateRange(2,120)] [int]$Seconds = 10,
    [ValidateRange(60,3600)] [int]$TimeoutSeconds = 900,
    [string]$EngineRoot,
    [string]$PackageRoot
)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$project = Join-Path $root 'Lastwatch.uproject'
$stamp = [DateTime]::UtcNow.ToString('yyyyMMdd-HHmmss-fff')
$report = Join-Path $root "Saved\Checks\Performance\$stamp"
$gameSaved = Join-Path $root 'Saved'
$prefix = @()
$work = $root
if ($PackageRoot) {
    $work = (Resolve-Path -LiteralPath $PackageRoot).Path
    # Measure the actual rendering process instead of the bootstrap launcher.
    $app = Join-Path $work 'Lastwatch\Binaries\Win64\Lastwatch.exe'
    $gameSaved = Join-Path $work 'Lastwatch\Saved'
} else {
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
    throw 'No existing benchmark executable found. Supply -EngineRoot for Unreal Editor or -PackageRoot for a Development package.'
}
if (!$Height.Count -or ($Height | Select-Object -Unique).Count -ne $Height.Count) {
    throw 'Choose 1080, 2160 or both once each.'
}
New-Item -ItemType Directory -Path $report -Force | Out-Null
Write-Host "Benchmark output $report"

function Get-WatchProcessCounters([int]$ProcessNumber) {
    # Only instantiate read-only Dedicated Usage counters for our child PID.
    # Object and counter names can vary on localized Windows installations.
    $category = [Diagnostics.PerformanceCounterCategory]::new('GPU Process Memory')
    $match = 'pid_' + $ProcessNumber + '_*'
    foreach ($instance in $category.GetInstanceNames()) {
        if ($instance -like $match) {
            [Diagnostics.PerformanceCounter]::new('GPU Process Memory','Dedicated Usage',$instance,$true)
        }
    }
}

function Invoke-WatchSample([int]$Pixels) {
    $width = [int]($Pixels * 16 / 9)
    $folder = Join-Path $report "$($Pixels)p"
    New-Item -ItemType Directory -Path $folder -Force | Out-Null
    $log = Join-Path $folder 'engine.log'
    $commands = 't.MaxFPS 0,r.VSync 0,r.ScreenPercentage 100,r.SecondaryScreenPercentage.GameViewport 100,r.DynamicRes.OperationMode 0'
    $flags = $prefix + @('-NoSteam','-NoMessaging','-unattended','-NoSound','-RenderOffScreen',
        '-windowed','-ForceRes','-NoSplash','-NoPause','-NoStartupMovies','-NoCrashDialog',
        '-NoLiveCoding','-NoLoadingScreen','-NoP4','-NoVSync','-WatchBenchmark',
        "-ResX=$width","-ResY=$Pixels","-WatchScenes=$Scenes","-WatchWarmup=$Warmup",
        "-WatchSeconds=$Seconds","-WatchStamp=$stamp",('-ExecCmds="' + $commands + '"'),('-abslog="' + $log + '"'))
    Write-Host "Running $($width)x$Pixels offscreen, uncapped, sound disabled"
    $child = Start-Process -FilePath $app -ArgumentList $flags -WorkingDirectory $work -WindowStyle Hidden -PassThru
    $number = $child.Id
    $memory = [Collections.Generic.List[object]]::new()
    $counters = @()
    $available = $true
    $watch = [Diagnostics.Stopwatch]::StartNew()
    $nextLookup = 1
    try {
        while (!$child.WaitForExit(500)) {
            if ($watch.Elapsed.TotalSeconds -gt $TimeoutSeconds) { throw "Benchmark timed out. See $log" }
            if (!$available) { continue }
            try {
                if (!$counters.Count -and $watch.Elapsed.TotalSeconds -ge $nextLookup) {
                    $counters = @(Get-WatchProcessCounters $number)
                    $nextLookup = $watch.Elapsed.TotalSeconds + 2
                }
                if ($counters.Count) {
                    $bytes = 0L
                    foreach ($counter in $counters) { $bytes += $counter.RawValue }
                    if ($bytes -gt 0) {
                        $memory.Add([pscustomobject]@{
                            UtcMs = [DateTimeOffset]::UtcNow.ToUnixTimeMilliseconds()
                            ProcessId = $number
                            DedicatedMiB = [Math]::Round($bytes/1MB,2)
                        })
                    }
                }
            }
            catch {
                $available = $false
                if (!$child.HasExited) { Write-Warning 'The Windows dedicated GPU counter is unavailable. Using Unreal RHI local memory when reported.' }
            }
        }
        $exit = $child.ExitCode
    }
    finally {
        foreach ($counter in $counters) { $counter.Dispose() }
        # Cleanup is limited to the offscreen process created above on timeout.
        if (!$child.HasExited) { $child.Kill(); $null = $child.WaitForExit(5000) }
        $child.Dispose()
        if ($memory.Count) { $memory | Export-Csv -LiteralPath (Join-Path $folder 'gpu-process.csv') }
    }
    if ($exit -ne 0) { throw "Benchmark exited with $exit. See $log" }
    $origin = Join-Path $gameSaved "Checks\Performance\$stamp\$($Pixels)p"
    foreach ($name in 'summary.csv','frames.csv') {
        $source = Join-Path $origin $name
        if (!(Test-Path -LiteralPath $source -PathType Leaf)) { throw "Missing $source. Check the benchmark build and $log" }
        if ($PackageRoot) { Copy-Item -LiteralPath $source -Destination (Join-Path $folder $name) }
    }
    $rows = @(Import-Csv -LiteralPath (Join-Path $folder 'summary.csv'))
    if ($rows.Count -ne $Scenes) { throw "Expected $Scenes scenarios. See $log" }
    foreach ($row in $rows) {
        if ([int]$row.ProcessId -ne $number) { throw 'Renderer PID did not match the measured process.' }
        $samples = @($memory | Where-Object { $_.UtcMs -ge [long]$row.StartUtcMs -and $_.UtcMs -le [long]$row.EndUtcMs })
        $peak = $null
        $method = 'Unavailable'
        if ($samples.Count) {
            $peak = ($samples | Measure-Object -Property DedicatedMiB -Maximum).Maximum
            $method = 'Windows Dedicated Usage'
        }
        elseif ([double]$row.RHILocalPeakMiB -gt 0) {
            $peak = [double]$row.RHILocalPeakMiB
            $method = 'RHI local'
        }
        $row | Add-Member -NotePropertyName DedicatedSamples -NotePropertyValue $samples.Count
        $row | Add-Member -NotePropertyName PeakVRAMMiB -NotePropertyValue $peak
        $row | Add-Member -NotePropertyName VRAMSource -NotePropertyValue $method
        if ([int]$row.GpuSamples -eq 0) {
            Write-Warning "No valid GPU frame times for $($row.Scenario). GPU fields in the overview will be empty."
            $row.MedianGpuMs = $null
            $row.P95GpuMs = $null
        }
        $row
    }
}

$results = @()
foreach ($pixels in $Height) {
    $results += @(Invoke-WatchSample $pixels)
    $results | Export-Csv -LiteralPath (Join-Path $report 'overview.csv')
}
$results | Format-Table Scenario,RenderX,RenderY,EffectivePct,MedianFPS,P05FPS,P95FrameMs,MedianGpuMs,PeakVRAMMiB,Valid -AutoSize
if (@($results | Where-Object { $_.Valid -ne '1' -or $_.NoSound -ne '1' -or $_.Capped -ne '0' }).Count) {
    throw 'At least one measurement missed the native resolution, cap, sound or sampling requirements. Inspect overview.csv.'
}
