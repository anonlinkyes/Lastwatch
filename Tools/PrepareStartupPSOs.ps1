# Run after a clean Windows Development cook, before cooking the delivery build.
# Only the two recordings from this run are passed to the engine.
#Requires -Version 7.0
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Folder,
    [Parameter(Mandatory)][string]$EngineRoot,
    [switch]$Refresh
)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$stage = (Resolve-Path -LiteralPath $Folder).Path
$game = Join-Path $stage 'Lastwatch/Binaries/Win64/Lastwatch.exe'
$editor = Join-Path $EngineRoot 'Engine/Binaries/Win64/UnrealEditor-Cmd.exe'
$project = Join-Path $root 'Lastwatch.uproject'
$cache = Join-Path $root 'Build/Windows/PipelineCaches/Startup_Lastwatch_PCD3D_SM5.spc'
$keys = foreach ($library in 'Global','Lastwatch') {
    (Get-Item -LiteralPath (Join-Path $root "Saved/Cooked/Windows/Lastwatch/Metadata/PipelineCaches/ShaderStableInfo-$library-PCD3D_SM5.shk")).FullName
}
if ((Test-Path -LiteralPath $cache) -and !$Refresh) { throw "Already prepared. Use -Refresh to replace $cache." }
if (!(Test-Path -LiteralPath $game) -or !(Test-Path -LiteralPath $editor)) { throw 'Check the package and engine folders.' }
$run = Join-Path $root ('Saved/Checks/Startup-' + (Get-Date -Format 'yyyyMMdd-HHmmss-fff'))
New-Item -ItemType Directory -Path $run | Out-Null
Write-Output "Logs in $run"
$recordings = foreach ($height in 1080,2160) {
    $width = [int]($height * 16 / 9)
    $log = Join-Path $run "$height.log"
    $flags = @('-NoSteam','-NoSound','-NoSplash','-NoStartupMovies','-unattended','-NoCrashDialog','-NoMessaging',
        '-NoLoadingScreen','-RenderOffScreen','-windowed',"-ResX=$width","-ResY=$height",'-ForceRes','-corelimit=12',
        '-NoVSync','-WatchPacing','-logPSO','-ini:Engine:[SystemSettings]:r.ShaderPipelineCache.ExcludePrecachePSO=1',
        '-ExecCmds="t.MaxFPS 0,r.VSync 0,r.ScreenPercentage 100,r.SecondaryScreenPercentage.GameViewport 100,r.DynamicRes.OperationMode 0"',
        "-abslog=""$log""")
    $process = Start-Process -FilePath $game -WorkingDirectory $stage -ArgumentList $flags -WindowStyle Hidden -PassThru
    if (!$process.WaitForExit(180000)) {
        if (!$process.HasExited) { $process.Kill() }
        throw "Capture timed out. See $log"
    }
    if ($process.ExitCode -or !(Select-String -LiteralPath $log -Pattern 'LASTWATCH PACING PASS' -Quiet) -or
        (Select-String -LiteralPath $log -Pattern ': Error:|Fatal error:|Ensure condition failed' -Quiet)) {
        throw "Pacing check failed. See $log"
    }
    $match = Select-String -LiteralPath $log -Pattern 'BoundPSOsOnly saved .*[/\\]([\w+.-]+\.rec\.upipelinecache)' | Select-Object -Last 1
    if (!$match) { throw "No new pipelines recorded. Supply a package without a bundled cache. See $log" }
    (Get-Item -LiteralPath (Join-Path $stage 'Lastwatch/Saved/CollectedPSOs' $match.Matches[0].Groups[1].Value)).FullName
}
$output = Join-Path $run 'Startup.spc'
$log = Join-Path $run 'Expand.log'
& $editor $project -run=ShaderPipelineCacheTools expand @recordings @keys $output -nop4 -NoSteam -NoSound -NoSplash -nullRHI -unattended -NoCrashDialog *> $log
if ($LASTEXITCODE -or !(Test-Path -LiteralPath $output) -or !(Get-Item -LiteralPath $output).Length -or
    !(Select-String -LiteralPath $log -Pattern 'Generated [1-9]\d* stable PSOs' -Quiet)) {
    throw "Expansion failed. Verify that both shader key files match the capture build. See $log"
}
New-Item -ItemType Directory -Path (Split-Path -Parent $cache) -Force | Out-Null
Copy-Item -LiteralPath $output -Destination $cache
Write-Output "Ready for a fresh Windows cook with $cache"
