# Lastwatch 0.4.32 · The flood register

This is the Foundry development branch. The [public Windows prerelease](https://github.com/anonlinkyes/Lastwatch/releases/tag/foundry-0.4.31) is still 0.4.31. To try the changes below, build from this checkout or use a matching 0.4.32 package.

## A walk through Mercy

Choose **New Game → Town start**, seed **1048**. The new streets belong to the autumn valley. Other regions retain their existing layouts.

- Visit the post office and open a letter to Els. Look for the same red cloth at the tailor, the inn, the chapel and the schoolhouse. Return to the relic archive once the watch has found all five accounts. Read them in one day, before the ledger resets.
- Walk into one of the 26 shops or up to one of the five street counters. Press **E** at the bench. A worktop can offer supplies, trade, repairs or information. Some offers require materials, an injury or a damaged defense. An unneeded ration stays available to the next visitor.
- Share supplies with the watch. Each daily allotment can be collected once across the whole party. Reading the radio with a fitted rumor log records the transmission for that particular keeper. Look for stamps on the Field Slate chart.
- Check the lane from the wind pumps to the bell. Watch for bolted blades, ropes, pennants and the high granary hoist. Follow the timber walks to Kiln Row, Bell Terrace and the western yards. Enter the ground floors through the open doors. Upper stories and roof spaces are scenery.
- Hold **Left Shift** to sprint, **Left Control** to crouch and press **Space** to jump. Fire a partial magazine, reload with **R**, then try an empty reload. Press **I** to inspect, **Q** or scroll to swap. Use the workbench to try another weapon. These are the default bindings.

## What changed

The Mercy Repeater uses a re-sculpted left hand and a new cassette grip. The other 15 loadouts have their own hand poses on the same 35-bone rig. The eight human rigs include workers, Mira and four defender appearances. The Runner, Drowned, Warden and Pip have separate meshes and motion sets. The game samples these clips alongside procedural adjustments for travel, grip and impact. Locally simulated shell casings can collide with shop fixtures. Player movement and combat still use Lastwatch's fixed-step rules.

The market has a shared service ledger, room collision, sheltered interiors and paths for roaming enemies and Pip. These changes affect session snapshots. Use the same commit on every PC. An unattended teammate scene exercises character rendering locally. Only a session on two different PCs can establish remote play.

## Build and verify

Start with a clean source checkout, Unreal Engine 5.9 and the toolchain in the [README](../README.md). The checked-in native assets are enough for building. Run the following from the repo root in PowerShell 7.

```powershell
.\Lastwatch.ps1 Check
.\Tests\Run.ps1
.\Lastwatch.ps1 Test -Jobs 9
.\Lastwatch.ps1 Play
```

The unattended development capture harness accepts `-game -NoSteam -NoSound -RenderOffScreen -unattended -WatchGallery -GallerySeed=1048 -GallerySet=Mercy` with UnrealEditor-Cmd and the project path. Run one set per process. Captures go under the game's `Saved/Screenshots/Gallery`. Review the run log for `LASTWATCH GALLERY PASS` and the expected screenshot count. The harness can also report failures in the log on a normal process exit.

| GallerySet | What to check |
| --- | --- |
| Mercy | Wind pump attachments, eaves, streets, signs, workrooms |
| Counters | Correct action at each counter and receipt after use |
| Arms | Equipped grip, aiming, impact and reload across the locker |
| Stitcher | Close frames around the compact gun's moving bolt |
| Carry | Four melee weapons and starter rifle through sprint and release |
| Keepers | Mira, workers, defender faces and equipment |
| TeamKit | Sixteen teammate loadouts, grips and feeding mechanisms |
| Footwork | Teammate crouch, both strafe directions, turn and shop landing |

Use `.\Tools\MeasureMorning.ps1 -PackageRoot Builds\Foundry32\Windows -Height 2160 -Scenes 4` on a development package for a timed offscreen benchmark. Keep the shader cache state and graphics settings comparable. Capture runs that write PNG files distort frame times.

## Art sources

All six new texture pairs come from the project's own material generators. Each source image is 4096 × 4096. Color maps contain roughness in alpha and use BC7. The corresponding tangent normals use Unreal's normal-map compression. The sign atlas contains 32 cells at 1024 × 512 each. The game selects streaming mips according to the view.

| Material | Use |
| --- | --- |
| WeatheredSkin | Complexion and creature surfaces |
| Herringbone | Coats and sewn cloth |
| Limewash | Repaired wall infill |
| FerryEnamel | Salvaged painted metal |
| MercySigns | Hand-lettered shop boards and relief |
| CartTrack | Wet clay, ruts and gravel in the streets |

For art work, keep a copy of hand-edited Blender scenes before regenerating. Use a separate authoring checkout. The importer creates assets in empty destination groups. Preserve the matching skeletons and clips as a set.

1. Export `Lastwatch.Foundry.Reference` and `Lastwatch.Foundry.OtherReference` in the editor with `-unattended -WatchFoundry -RenderOffScreen -NoSteam`. These read gameplay motion and mechanism data.
2. With Blender 4.5, run the scripts in `Tools/Foundry` from the project root using `--background --factory-startup --disable-autoexec --python-exit-code 1 --python` followed by the path. Use `Export.py` for the starter, `OtherGrips.py` for the locker and `Cast.py -- keepers`, `Cast.py -- foes`, `Cast.py -- companion` for the other rigs. Outputs stay under `Saved/Foundry`.
3. Check poses with `MotionCheck.py`, `OtherCheck.py`, `CastCheck.py` and the matching movement and contact checks. Use `Lastwatch.Foundry.Bake` first, then `Lastwatch.Foundry.Weapons` with `-FoundryWeapons` and `Lastwatch.Foundry.Cast` with the matching `-FoundryKeepers`, `-FoundryFoes` or `-FoundryCompanion` flag. These editor actions use the same unattended flags as the references.
4. Bake the new texture sets separately with `Tools/MakeMaterials.ps1 -Mercy`, `-Signs` and `-Track`. Import in the editor using `Tools/BuildGear.py` with `-MercyOnly` and `-CartTrack` in separate runs, then `Tools/BuildSigns.py`. The importers preserve existing images. For a fresh bake, work with empty texture destinations.
5. After a texture import, run `Lastwatch.Foundry.PortableArt` with `-WatchFoundry -PortableArt -unattended` to keep relative source references without machine-specific Interchange paths. Follow [the source-control guide](SourceControl.md) before staging. Keep generated masters, local playtests and logs out of Git.
