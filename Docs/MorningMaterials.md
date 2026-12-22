# Lastwatch texture audit

On 21 December 2026, all **30 project textures** in [Content/Art/Morning](../Content/Art/Morning/) matched a source TGA by name. Each source header reported 4096 × 4096 pixels, 32 bits per pixel. The local masters were split across [ArtSource](../Build/ArtSource/) (23), [GearSource](../Saved/Checks/GearSource/) (6) and [CanopySource](../Saved/Checks/CanopySource/) (1).

## How the artwork was made

[MaterialLab](../Tools/MaterialLab.cpp) and its [bake script](../Tools/MakeMaterials.ps1) generate 29 maps from project-authored patterns at 4096 × 4096. The 14 surface families each have a `_CR` map for color and roughness in alpha and a `_N` normal map derived from height differences across the surface, including tile edges.

| Unreal import | Families or texture | Maps |
| --- | --- | ---: |
| [Village](../Tools/BuildMorningMaterials.py) | RiverShale, PitchPine, BlueIron, Oilskin | 8 |
| [Landscapes](../Tools/BuildLivingValley.py) | SnowSlab, TidalSand, SaltTide, BurntBark | 8 |
| [Creatures](../Tools/BuildHide.py) | Husk, Brine, Cinder | 6 |
| [Equipment and fur](../Tools/BuildGear.py) | Saddle, Flint, GuardHair | 6 |
| [Sky](../Tools/BuildHorizon.py) | T_Conjunction, packed clouds and stars | 1 |
| [Foliage](../Tools/BuildCanopy.py) | T_Canopy, plant silhouettes and color | 1 |

The separate [botanical drawing script](../Tools/CanopyAtlas.cjs) makes the foliage atlas from 16 tiles of 1024 × 1024 each. Neither generator reads external images. This review traces the recipes and filenames. It does not certify ownership or licensing.

## What Unreal loaded

The [UE 5.9 runtime report](../Source/Lastwatch/WatchMaterials.cpp) listed the same 30 names in each run below, all 4096 × 4096 with 13 mip levels. Windows used BC5 for 14 normal maps and BC7 for the other 16 textures. Counts below come from each gallery's final report.

| Local evidence | PNG size | All 13 levels resident | Remaining maps |
| --- | --- | ---: | --- |
| [0.4.28 extracted ZIP](../Saved/Checks/TerrainTrials-20261221-074643-522/game.log), lines 1098–1127 · [24 captures](../Saved/Checks/TerrainTrials-20261221-074643-522/Gallery) · [Asset list](../Saved/Checks/TerrainTrials-20261221-074643-522/Residency.csv) | 3840 × 2160 | 22 | 2 at 12 levels, 6 at 7 |
| [0.4.27 extracted ZIP](../Saved/Checks/TerrainMorning-20261221-071327-649/game.log), lines 1097–1126 · [24 captures](../Saved/Checks/TerrainMorning-20261221-071327-649/Gallery) | 3840 × 2160 | 22 | 2 at 12 levels, 6 at 7 |
| [Lens26, editor game](../Saved/Checks/Lens26-20261221-065114-530/game.log), lines 1819–1848 | 2560 × 1440 | 20 | 2 at 10 levels, 8 at 7 |
| [Cuff26, editor game](../Saved/Checks/Cuff26-20261221-064954-093/game.log), lines 1831–1860 | 3840 × 2160 | 20 | 6 at 10 levels, 4 at 7 |
| [Sky4k24, packaged](../Saved/Checks/Sky4k24-20261221-063151-622/game.log), lines 1097–1126 | 3840 × 2160 | 22 | 2 at 12 levels, 6 at 7 |

The [packaged 0.4.26 ferry run](../Saved/Checks/Ferry26-20261221-065421-014/game.log) rendered 35 [survival captures](../Saved/Checks/Ferry26-20261221-065421-014/Survival/02-Ferry.png) at 3840 × 2160 and passed at line 1117. Its only texture report came at startup (lines 1009–1038). All 30 sizes and formats matched, with 13 levels resident for the sky and 7 for each other map. Final residency is unknown. The [separate logic check](../Saved/Checks/Suite0426-20261221-065348-080/game.log) had rendering disabled (`-nullrhi`), so every residency count was zero.

**4K output** describes the frame, as in the [cuff close-up](../Saved/Checks/Cuff26-20261221-064954-093/Gallery/560-Close.png), [village square](../Saved/Checks/Sky4k24-20261221-063151-622/Gallery/280-Square.png) and [twilight](../Saved/Checks/Sky4k24-20261221-063151-622/Gallery/303-Twilight.png) captures. **4K texture** describes the largest available map level. Unreal streams levels as needed. Even a fully resident map can sample smaller levels at a distance. The reports are snapshots, so they cannot establish which level each pixel used.

The count covers project texture assets. It excludes meshes, material graphs and runtime render targets. Unreal defaults, fonts, plugin resources and fallback textures were outside the inventory. Their dimensions and provenance remain unverified. The capture and log links point to local test outputs.
