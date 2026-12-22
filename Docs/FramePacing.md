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
.\Tools\MeasureMorning.ps1 -PackageRoot $stage -Height 1080,2160 -Scenes 4 -Warmup 3 -Seconds 6
```

The editor pacing check switches rapidly between seeds during generation. The packaged check runs the ordinary transitions, then the controls, screen captures and two-process loopback test. Use `-VisualOnly` to skip loopback. A successful result on one PC gives no evidence about Steam relay connectivity or internet latency.

## Reading the results

The pacing drill runs the real controller in an unattended, offscreen solo session with a fixed 144 Hz input and simulation accumulator clock. The authoritative simulation still steps at 60 Hz. It samples forward camera travel for 51 frames of steady sprint, aims, fires once, measures 66 frames during the reload, switches weapons mid-exchange and enters two more terrain layouts. Watch for repeated camera positions, held reload poses, oversize steps or missing geometry. The motion checks are deterministic. Rendering throughput is measured separately.

The log markers distinguish four different costs.

- `LASTWATCH TRANSITION` measures wall time spent inside the controller's world presentation for the seed change.
- `LASTWATCH TERRAIN ready` reports elapsed time to the last registered page and the most expensive upload slice. A 2 ms budget is checked **between** pages. A single upload can take longer. The view fades in once the scene is assembled.
- `LASTWATCH PIPELINES` tracks the requested material variants in packaged builds with component precaching available. Completion means those requests returned. Other engine and material pipelines may still be created later.
- `LASTWATCH PACING` reports motion samples, registered terrain triangle count, peak presentation time, worst interval between observations, and process-wide runtime pipeline creation counters. Hitches can occur before play starts. One frame can include several slow pipeline creations. Use `-LogCmds="LogPSOHitching Verbose"` on a diagnostic run for details.

The separate `MeasureMorning` benchmark waits for terrain, warms each scene, then measures wall-clock intervals at native resolution with no frame cap, VSync or sound. Look in the printed `Saved\Checks\Performance` folder for `summary.csv` and `frames.csv`. Reject rows with `Valid=0`. Compare the same resolution, scenario, compiler configuration and machine. Inspect the 95th and 99th percentiles as well as the worst frame. Warm runs do not measure a new player's first launch.

For a visual inspection, append `-WatchPacingShots` to a `-WatchPacing` run with `-NoSteam -unattended -RenderOffScreen -windowed -ResX=1920 -ResY=1080 -ForceRes`. Inspect `Lastwatch\Saved\Screenshots\Interrupt` in the package. Keep screenshot readbacks out of timed comparisons.
