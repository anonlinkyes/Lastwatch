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
python Tools/AuditTreads.py Saved/Checks/Steady60 --rate 60
python Tools/AuditTreads.py Saved/Checks/Stop30 --rate 30
python Tools/AuditTreads.py Saved/Checks/Injury120 --rate 120 --injury
```

The study scripts a path on level ground and samples the final animated feet. The CSV includes both sole positions and the audio director's calls. The WAV is the isolated game mix of those calls at 48 kHz stereo. Only the study keeps the director active with sound disabled. The audit infers a landing from a lift over 2.5 mm followed by floor contact. It checks side, frame, ground clearance, location, slide and drag. It checks for a rise in the samples within 4 ms of the expected arrival after acoustic travel time. A still creature should be silent. Device latency, competing sounds and network corrections are separate concerns.

For timings, run `.\Tools\MeasureMorning.ps1 -PackageRoot Builds\Mercy33\Windows -Height 2160 -Scenes 4 -Warmup 3 -Seconds 10` separately from screenshots. Compare runs on the same hardware, resolution and graphics settings. The standard suite includes a seed 1049 snow control alongside the 1048 scenes.

## Rebuild the changed art

Use an isolated authoring checkout with empty destinations for the assets being imported. Preserve other assets and follow the [Foundry workflow](Foundry32.md#art-sources) and [source-control checks](SourceControl.md).

- **Icehouse**. Export the existing other-weapon references. In Blender 4.5, run `Tools/Foundry/OtherGrips.py`, `OtherCheck.py` and `IcehouseCheck.py`. The last check measures weighted glove vertices against all six moving core envelopes and the cylinder for 241 poses. It also checks opposition, grip drift and glove intersections. Run the editor's `Lastwatch.Foundry.Weapons` with `-WatchFoundry -FoundryWeapons -FoundryGun=5`. Only the W05 reload clip changed. Inspect compressed playback separately.
- **Mercy paper**. Run `.\Tools\MakeMaterials.ps1 -Paper -Threads 9`, then the editor Python importer `Tools/BuildSigns.py` with `-MercyPaper`. Run `Lastwatch.Foundry.PortableArt` with `-WatchFoundry -PortableArt -MercyPaper -unattended` to remove machine paths. The original artwork in `Tools/MercyPaper.inl` uses sixteen 1024 × 1024 cells on one 4096 × 4096 color/roughness atlas and a matching normal atlas. The existing sign shader renders them in one additional mesh section. Keep tile order and mounts in `MercyPrints.h` in sync.

All captures, work files, mixed audio, logs, builds and archives stay local. Use the same build on every participant's PC. A local two-process check cannot establish remote play.
