# Lastwatch 0.4.33 · What Mercy kept

Choose **New Game → Town start**, seed **1048**. This source build follows [Foundry 0.4.32](Foundry32.md). The [Windows notes](Mercy33.txt) describe the separate local package.

## A walk from the kitchen

Approach Jo from the left side of the serving hatch. The round enamel bowl now hangs above the customer's sight line. Listen to the four taps and look for the long mark. Try the centre of the hatch in rain, then visit the post office. Read the letter to Els. Look for the red handprint at the tailor, count the children in the school drawing and compare the chapel register with the clock. The existing flood story connects them.

Look under the counter at the pottery and along the wall behind the wheel. The flue belongs to the kiln again. Look for suspended fish, a saddler's rack, the gunsmith's magazine counts and the eyepiece on the surveyor's telescope. Watch the workers' hands while they turn and talk. With the Icehouse equipped, fire a few rounds and press **R**. The support hand should follow the carrier down and back to the cylinder.

At night, follow a single creature through a turn. A loaded boot should stay put while the other steps. Listen for the trailing foot after a leg injury. The visible stance and the positional footstep now come from the same blended legs. Combat, speed, damage, ammo changes and attack timers keep their existing rules.

## Reproduce the checks

Use the [project prerequisites](../README.md) with UE 5.9. Run `.\Tests\Run.ps1` and `.\Lastwatch.ps1 Test -Jobs 9` from PowerShell 7. The checked-in art is sufficient. For a packaged Development build, the following example runs the kitchen walk without Steam or an audio device.

```powershell
$game = Resolve-Path .\Builds\Mercy33\Windows\Lastwatch\Binaries\Win64\Lastwatch.exe
$flags = @(
    '-NoSteam', '-NoSound', '-NoSplash', '-unattended', '-RenderOffScreen',
    '-windowed', '-ResX=3840', '-ResY=2160', '-ForceRes', '-NoVSync',
    '-ExecCmds="t.MaxFPS 0,r.VSync 0,r.ScreenPercentage 100,r.SecondaryScreenPercentage.GameViewport 100,r.DynamicRes.OperationMode 0"',
    '-WatchGallery', '-GallerySeed=1048'
)
Start-Process -FilePath $game -ArgumentList ($flags + '-GallerySet=Hatch') -WindowStyle Hidden -Wait
```

Run one set per process. Look for `LASTWATCH GALLERY PASS` and no failure markers in the game's log. Copy each result out of `Lastwatch/Saved/Screenshots/Gallery` before repeating a set. Filenames are reused.

| Set | What it exercises |
| --- | --- |
| Hatch | Three first-person approaches to Jo in clear weather and rain, from the lane to the service point |
| Keepers | Separate portrait cameras including 368-Jo. Compare these with Hatch |
| Doors | Walk in to each of 26 desks and back out. Check floor, doorway clearance, shelter and the interaction target |
| Showers | Repeat at seven shops in rain, including the street view |
| Counters | Use all 31 counters and check the receipts |
| Mercy | Street, wind pump and workshop details |
| Cylinder | Icehouse at ready, aim, fire and fifteen reload phases |
| Arms | General weapon poses and magazine contacts |
| Treads | Runner, Drowned and Warden walking, limping, sprinting, curving, pivoting and standing still |

For the two-visit kitchen quest, run the same executable with the display flags above. Replace `-WatchGallery`, `-GallerySeed=1048` and `-GallerySet=Hatch` with `-WatchTitle -WatchSupperStudy`. This starts on the title screen, chooses Town with the default seed 1048 and drives the controller to the hatch, the chair, the radio and back to Jo. Look for `LASTWATCH SUPPER PASS` and seven captures under `Lastwatch/Saved/Screenshots/Supper`. The clue view must fit the whole enamel rim between the HUD elements.

### Footsteps

Use `-GallerySet=Treads -TreadRate=60`. Repeat with 30 and 120. These are simulation samples per second, independent of GPU frame rate. Add `-TreadStop` for a stop mid-route, or `-TreadInjury` for three sprint-to-limp transitions. Keep the nine output sets in separate folders. For example, with Python 3 or Blender's bundled Python interpreter, run the following on the corresponding folders.

```powershell
python -m unittest Tests.TestAuditTreads
python Tools/AuditTreads.py Saved/Checks/Steady60 --rate 60
python Tools/AuditTreads.py Saved/Checks/Stop30 --rate 30
python Tools/AuditTreads.py Saved/Checks/Injury120 --rate 120 --injury
```

The study scripts a path on level ground and samples the final animated feet. The CSV includes both sole positions and the audio director's calls. The WAV is the isolated game mix of those calls at 48 kHz stereo. Only the study keeps the director active with sound disabled. The audit infers a landing from a lift over 2.5 mm followed by the first sample at or below the floor. A positive height, even 0.0004 cm during a slow stop, is still airborne. The regression tests check an on-time, early, late and silent cue. It checks side, frame, ground clearance, location, slide and drag. It checks for a rise in the samples within 4 ms of the expected arrival after acoustic travel time. A still creature should be silent. Device latency, competing sounds and network corrections are separate concerns.

For timings, run `.\Tools\MeasureMorning.ps1 -PackageRoot Builds\Mercy33\Windows -Height 2160 -Scenes 4 -Warmup 3 -Seconds 10` separately from screenshots. Compare runs on the same hardware, resolution and graphics settings. The standard suite includes a seed 1049 snow control alongside the 1048 scenes.

### Mercy validation

We tested Mercy `c8e3bb2` against Foundry `d2a2b46`. The follow-up commit covers the offline audit, its tests and these notes.

- **Player view** — The normal approach from the left at the kitchen now clears Jo’s face. The raised bowl and its four marks stay in view when looking up. All six approaches and the controller-driven two-visit quest passed. The clue camera deliberately changed angle.
- **Shops** — Twenty-six dry routes and seven rain repeats reached the correct desks and returned outside. All 31 counter interactions passed. Compare the letter at the post office, the handprint at the tailor and the high-water chart behind the surveyor’s telescope. These are separate from the portrait cameras.
- **Hands** — The measured slip of the hand relative to the Icehouse carrier during the exchange fell from 56.63 mm to 0.015 mm in the 241-pose Blender study. The glove still masks the cylinder briefly. Between poses, the contact pads pressed about 0.16 mm into the core envelope.
- **Sound** — On the level 60 Hz route, the old study found 5 of 149 cues on the measured landing foot and frame. The new study found 167 of 167. Across nine sets at 30, 60 and 120 Hz, all 897 landings in 117 trials had the correct foot, frame and audio rise. The latest measured onset was 2.60 ms after expected acoustic arrival. These counts include the first second, which the internal game tally skips.

#### Native 4K comparison

**Foundry 0.4.32 → Mercy 0.4.33**, Windows Development, UE 5.9, RTX 5090, D3D12. Each build ran four times at native 3840 × 2160 with dynamic resolution, VSync, frame cap, Steam and sound disabled. Each scene warmed for 3 s and ran for 10 s. Run order was 32/33, 33/32, 33/32, 32/33. Town, storm and opening use seed 1048. Snow uses 1049. Storm simulates 24 attackers and three additional players.

| Scene | Median FPS | p95 frame ms | p99 frame ms | Peak VRAM MiB |
| --- | ---: | ---: | ---: | ---: |
| Mercy town | 220.0 → 221.3 | 6.02 → 5.98 | 6.88 → 7.01 | 2713 → 2724 |
| Boreal squall | 258.5 → 260.1 | 5.23 → 5.19 | 6.30 → 6.13 | 2713 → 2788 |
| Storm defence | 202.9 → 198.5 | 6.46 → 6.53 | 7.33 → 7.48 | 2720 → 2796 |
| Bracken fire | 226.3 → 223.6 | 5.88 → 5.92 | 6.89 → 6.88 | 2745 → 2824 |

FPS and p95 are medians of the four run summaries. The p99 uses all frame times for each scene and build. VRAM is the largest Windows dedicated-memory sample for the game process. Across 35,462 Foundry and 35,334 Mercy frames, neither build exceeded 16.67 ms. The slowest frames were 13.03 and 12.75 ms respectively.

Town FPS changed by less than 1%. The storm median fell 2.1%, with slower results in three pairs and a faster result in the fourth. Peak memory rose 79 MiB across the suite. These short offscreen runs exclude cold-start compilation, audio-device latency and live multiplayer.

## Rebuild the changed art

Use an isolated authoring checkout with empty destinations for the assets being imported. Preserve other assets and follow the [Foundry workflow](Foundry32.md#art-sources) and [source-control checks](SourceControl.md).

- **Icehouse**. Export the existing other-weapon references. In Blender 4.5, run `Tools/Foundry/OtherGrips.py`, `OtherCheck.py` and `IcehouseCheck.py`. The last check measures weighted glove vertices against all six moving core envelopes and the cylinder for 241 poses. It also checks opposition, grip drift and glove intersections. Run the editor's `Lastwatch.Foundry.Weapons` with `-WatchFoundry -FoundryWeapons -FoundryGun=5`. Only the W05 reload clip changed. Inspect compressed playback separately.
- **Mercy paper**. Run `.\Tools\MakeMaterials.ps1 -Paper -Threads 9`, then the editor Python importer `Tools/BuildSigns.py` with `-MercyPaper`. Run `Lastwatch.Foundry.PortableArt` with `-WatchFoundry -PortableArt -MercyPaper -unattended` to remove machine paths. The original artwork in `Tools/MercyPaper.inl` uses sixteen 1024 × 1024 cells on one 4096 × 4096 color/roughness atlas and a matching normal atlas. The existing sign shader renders them in one additional mesh section. Keep tile order and mounts in `MercyPrints.h` in sync.

All captures, work files, mixed audio, logs, builds and archives stay local. Use the same build on every participant's PC. A local two-process check cannot establish remote play.
