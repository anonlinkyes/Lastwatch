# Testing first-person movement and frame pacing

Use a Windows Development build from the branch under test. The public 0.4.28 build predates the pacing drill. Keep the editor and other GPU workloads closed during comparisons. All probes below use Steam-off sessions.

## Repeatable checks

Run these in PowerShell 7 from the project root. Set `$stage` to the folder with the packaged `Lastwatch.exe` beside `Engine` and `Lastwatch`.

```powershell
.\Tests\Run.ps1
.\Lastwatch.ps1 Test
.\Lastwatch.ps1 Pacing
$stage = 'Builds\Windows'
.\Tools\CheckPackaged.ps1 -Folder $stage -Pacing -Height 2160 -FrameCap 0 -ExpectParty -ExpectCompanion
.\Tools\CheckPackaged.ps1 -Folder $stage -NetworkMotion -FrameCap 0
.\Tools\CheckPackaged.ps1 -Folder $stage -NetworkMotion -FrameCap 0 -LossPct 5 -LatencyMs 30
.\Tools\MeasureMorning.ps1 -PackageRoot $stage -Height 1080,2160 -Scenes 4 -Warmup 3 -Seconds 6
```

The editor pacing check switches rapidly between seeds during generation. The packaged check runs the ordinary transitions, then the controls, screen captures and two-process loopback test. Use `-VisualOnly` to skip loopback. A successful result on one PC gives no evidence about Steam relay connectivity or internet latency.

The motion-only run renders two 960×540 offscreen instances on loopback. Both controllers request a sprint down the same lane. Between 3 m and 8 m, each reports the number of held samples, reversals, largest step and greatest distance ahead of its latest known position. Packet simulation applies to each process's outgoing traffic. The test checks that Unreal acknowledged both settings. A pause at the last known position is possible if the guest runs out of snapshots. A pass checks forward progress and bounds, and does not require zero holds.

## Prepare the Windows startup pipelines

The Windows cook now writes shader keys. Use a Development package from that same cook, initially without a bundled pipeline cache. The capture needs a rendering-capable Windows machine. The following example assumes the editor and game targets have been built.

```powershell
$ue = "$HOME\Epic Games\UE_5.9"
$capture = Join-Path $PWD 'Saved\StartupCapture'
$delivery = Join-Path $PWD 'Saved\StartupDelivery'
function Invoke-WatchCook([string]$Destination) {
    & "$ue\Engine\Build\BatchFiles\RunUAT.bat" BuildCookRun "-project=$PWD\Lastwatch.uproject" -noP4 -nocompile -nocompileeditor -skipbuild -platform=Win64 -clientconfig=Development -cook -AdditionalCookerOptions=-NoSteam -map=/Engine/Maps/Entry -stage -prereqs -pak -archive "-archivedirectory=$Destination" -nodebuginfo -unattended -NoSplash -NoSound -NoCrashDialog
    if ($LASTEXITCODE) { throw 'Windows cook failed' }
}
Invoke-WatchCook $capture
.\Tools\PrepareStartupPSOs.ps1 -Folder "$capture\Windows" -EngineRoot $ue
Invoke-WatchCook $delivery
$stage = "$delivery\Windows"
```

The script records missed pipelines during the 1080p and 2160p drills and expands the two new recordings against the global and game shader keys. The resulting `Build/Windows/PipelineCaches/Startup_Lastwatch_PCD3D_SM5.spc` stays local. Future Windows cooks use it automatically. For a fresh capture after engine or renderer changes, set the old generated file aside before the capture cook. Never mix captures and keys from different cooks. The bare checkout needs this preparation to get startup coverage.

Check the delivery cook for the number of PSOs written. On launch, look for `Opened FPipelineCacheFile`, the number of precompiled tasks and missing shaders, then `LogPSOHitching` and `PSOPrecacheState: Missed`. A pipeline can be requested but finish too late. Record both the first launch of this package and a second launch. Neither establishes a cold driver cache.

## Reading the results

The pacing drill runs the real controller in an unattended, offscreen solo session with a fixed 144 Hz input and simulation accumulator clock. The authoritative simulation still steps at 60 Hz. It samples forward camera travel for 51 frames of steady sprint, aims, fires once, measures 66 frames during the reload, switches weapons mid-exchange and enters two more terrain layouts. Watch for repeated camera positions, held reload poses, oversize steps or missing geometry. The motion checks are deterministic. Rendering throughput is measured separately.

The log markers distinguish four different costs.

- `LASTWATCH TRANSITION` measures wall time spent inside the controller's world presentation for the seed change.
- `LASTWATCH TOWN ready` measures prop replacement, including time spent waiting between frames, and the most expensive game-thread slice.
- `LASTWATCH TRAVEL` checks a trigger press held across travel, visibility before sprint, and a deliberate shot after release. It separates pipeline hitches through frame 59 from those observed during the remaining drill. First-visible time includes the original fade at the fixed test cadence.
- `LASTWATCH TERRAIN ready` reports elapsed time to the last registered page and the most expensive upload slice. A 2 ms budget is checked **between** pages. A single upload can take longer. The view fades in once the scene is assembled.
- `LASTWATCH PIPELINES` tracks the requested material variants in packaged builds with component precaching available. Completion means those requests returned. Other engine and material pipelines may still be created later.
- `LASTWATCH PACING` reports motion samples, registered terrain triangle count, peak presentation time, worst interval between observations, and process-wide runtime pipeline creation counters. Hitches can occur before play starts. One frame can include several slow pipeline creations. Use `-LogCmds="LogPSOHitching Verbose"` on a diagnostic run for details.

The separate `MeasureMorning` benchmark waits for terrain, warms each scene, then measures wall-clock intervals at native resolution with no frame cap, VSync or sound. Look in the printed `Saved\Checks\Performance` folder for `summary.csv` and `frames.csv`. Reject rows with `Valid=0`. Compare the same resolution, scenario, compiler configuration and machine. Inspect the 95th and 99th percentiles as well as the worst frame. Warm runs do not measure a new player's first launch.

For a visual inspection, append `-WatchPacingShots` to a `-WatchPacing` run with `-NoSteam -unattended -RenderOffScreen -windowed -ResX=1920 -ResY=1080 -ForceRes`. Inspect `Lastwatch\Saved\Screenshots\Interrupt` in the package. Keep screenshot readbacks out of timed comparisons.
