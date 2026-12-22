# Lastwatch • Field Trials 0.4.28

**[Download the Windows ZIP](https://github.com/anonlinkyes/Lastwatch/releases/download/field-trials-0.4.28/Lastwatch-04-FieldTrials.zip)** · [GitHub release](https://github.com/anonlinkyes/Lastwatch/releases/tag/field-trials-0.4.28) · [Included README](FieldTrials04.txt) · [First watch](FirstWatch.md) · [Friends](OnlinePlay.md) · [Spellbook](Spellbook.md) · [Roadmap](LastwatchRoadmap.md)

The local ZIP passed extraction and startup by **7:37 a.m. Central on December 21, 2026**. The same archive was published as a GitHub prerelease that evening. The full signed-out download matched the SHA-256 below. The earlier [0.4.27 morning test](MorningProgress.md) and Interim03 are preserved locally. The [local launcher](../Builds/FieldTrials04/Windows/Lastwatch.exe), [gallery](MorningGallery.html) and linked test outputs are on the development PC.

1. In Windows File Explorer choose **Extract All**. Use a short, writable path. Open the extracted **Windows** folder and launch **Lastwatch.exe** beside Engine and Lastwatch.
2. Choose **New Game → Begin story** with **N, S**. For the quicker armed start at Mercy choose **N, D**. For offline play you can run `.\Windows\Lastwatch.exe -NoSteam` in PowerShell from the folder with the README.
3. Use Windows 10 or 11 x64, a DirectX 12 graphics driver, keyboard and mouse. Allow 4 GB free while extracting. The x64 Visual C++ runtime installer is in `Windows\Engine\Extras\Redist\en-us` if missing. No editor is needed.

| Archive check | Result |
| --- | --- |
| ZIP / expanded bytes | 1,147,586,377 / 1,354,280,851 |
| Extracted SHA-256 comparison | All 41 files matched. A second comparison after playtesting at 8:10 a.m. Central confirmed the original ZIP hash and zero differences in the extracted files. Includes README, notices, Steam runtime and the x64 prerequisite. |
| Packaging review | No logs, saves, project source or loose user config in the file list. Four staged configuration files had no populated credentials in the checked fields. |
| SHA-256 | `FF3D0F1857F61FF610150C76722D8B9B9A9E6ED9345C4168F61F263AAF28AC50` |

## Playing with friends

**Remote Steam play is unverified.** Everyone needs this exact ZIP, separate online Steam accounts and a Steam friendship with the host. Close other copies. Steam can show Spacewar while the game uses development App ID 480.

- The host starts **N, H**. After the watch opens, **C** requests a join code. Check that the text begins with **LW4-** before sending privately. If the clipboard was busy, retry C. The code contains the host's Steam ID.
- A guest copies the whole code and presses **J, V** on the title screen. Allow up to 40 seconds. After a failed connection, check that the host is still playing, then retry **J, V** from the title. **Escape** opens the roster. Co-op starts at Mercy. The host must stay in the game.
- Interim03 was still using App ID 480 during the check. Both tested runtime paths had inbound TCP and UDP blocks on the active Public profile. The top-level launchers had no matching rule. The effect on Steam relays is unknown. See [paths and first two-PC test](OnlinePlay.md). No Windows security settings changed.

## What is in the build

Bracken Ferry falls as an unnamed invader reaches for the player. A flash leaves the survivor on the road to Mercy. Learn to move, recover supplies, cross the blue light and take up the town's defense. Individual stories, letters, keepsakes and a choice over the spring connect night defense to exploration. The story and the twenty-year interval are provisional.

- **Left Shift**, **Space** and **Left Ctrl** sprint, jump and crouch. Use **B** for parts, prices and weapon stats. Twelve firearms and four melee weapons fill a two-slot loadout. **Q** switches the active weapon. Headshots deal 1.5× and hidden weak spots 2×. Leg hits slow foes. Head and weak-spot bonuses never multiply together.
- Press **P** for fire, ice, lightning, blood and wards. Each has two spells. **I** opens Round trials inside the book. Preview locked spells, prices and both attack orders without changing your loadout. **Enter** binds a spell in the book. **F** casts in play and **V** cycles spells. Land three useful night casts or block with three wards to train a school. That opens a memory, a weapon effect and a gate enchantment.
- **M** opens the Field Slate. Build the rumor log, local chart and relic detector. Fish, farm, chop, mine, use the bench, train Pip and learn what happened at the ferry. The four compact seeded landscapes cover forest, snow, desert and an island. Protect Mercy, find three relics, settle the well and continue to a second watch. Solo has checkpoints. Co-op depends on the running host.

## Evidence for 0.4.28

| Check | Verified result |
| --- | --- |
| [Editor](../Saved/Checks/20261221-073428-324/Report/index.json) and [packaged Win64](../Saved/Checks/SuiteTrials-20261221-073633-660/Report/index.json) | 314 successful checks in each. These are two runs of the same suite. |
| [Extracted root launcher](../Saved/Checks/WatchTitle-20261221-073648-261.log) and [images](../Saved/Checks/Lastwatch-04-FieldTrials/Windows/Lastwatch/Saved/Screenshots/Watch) | Forced 3840 × 2160 offscreen at a 60 FPS test limit. Menus, bindings, Escape, resume and HUD modes passed. |
| [35 opening captures](../Saved/Checks/FerryTrials-20261221-073713-451/Survival) and [log](../Saved/Checks/FerryTrials-20261221-073713-451/game.log) | Scripted game inputs passed the opening, road, jump, crouch, satchel, ward, gun locker, guide, attachments, spell, aim, fire, reload, swap, melee, craft and first-night hit. |
| [Spellbook input](../Saved/Checks/BookTrials-20261221-073944-257/game.log) and [nine previews](../Saved/Checks/InfoTrials-20261221-074013-439/Gallery) | All five schools, five locked previews, remapping, a 6 HP blood miss and recovery. The preview leaves resources and bindings alone. |
| [Ten casts](../Saved/Checks/SpellTrials-20261221-074054-463/game.log) and [element reactions](../Saved/Checks/CastingTrials-20261221-073853-651/Gallery) | Ten staged spells, including two wards, and ten separate contact setups. Steam, fracture, flashover and ice conduction have distinct responses. |
| [Weapons](../Saved/Checks/ArmsTrials-20261221-074155-377/Gallery), [melee](../Saved/Checks/EdgesTrials-20261221-073728-752/Gallery) and [reload](../Saved/Checks/LoadTrials-20261221-074000-198/Load) | All 16 attacks landed in controlled setups. Four close strikes had 267 frames. Short-range flame cones gave way to thinner embers. The empty gun fired 12 shots with 12 plumes, ejected the spent tray, received its replacement and cycled the chamber. |
| [Score](../Saved/Checks/ScoreTrials-20261221-074041-009/game.log) | Four Suno recordings in the package, nine cues, 21 scenes and 20 transitions. Muting and restoring worked in memory. No speaker output was tested. |
| [Two players](../Saved/Checks/AdventureNet-20261221-133651-288/evidence.json), [ten players](../Saved/Checks/PartyStress-20261221-133708-195/evidence.json), [version fence](../Saved/Checks/VersionFence-20261221-133854-391/evidence.json) | Two local processes defended six nights on two seeds, activated all three relays and finished with a 100-health beacon. Ten participants, a replacement guest and 20 retained shots passed with 55 ms simulated lag and 3% packet loss. The 0.4.27 host rejected a 0.4.28 client before allocating a slot. |
| [Magic](../Saved/Checks/ArtsNet-20261221-133800-229/evidence.json), [fishing](../Saved/Checks/CreelNet-20261221-133927-210/evidence.json), [yard](../Saved/Checks/YardNet-20261221-134049-777/evidence.json) and [Ruth’s Answer](../Saved/Checks/AnswerNet-20261221-134200-316/evidence.json) | Local peers agreed on five schools, two refits, ally protection, training, independent catches, bait, training impacts and a retained frost charge. A guest's coil failed outside range then restored 6 HP to the host. All network checks used one PC with Steam disabled. |

### Combat, countryside and progression

- In the [first ice practice run](../Saved/Checks/PracticeTrials-20261221-080452-720/game.log) the script recorded two shots when it expected one under concurrent load. The [same extracted build at a fixed 60 Hz](../Saved/Checks/FrostFixed28-20261221-080603-476/game.log) passed. Three useful casts earned Deep frost. A missed shot kept the charge. A normal torso hit spent it and reduced a skeleton's speed from 2.450 to 0.784 m/s after recoil, a 68% reduction. An uncharged follow-up left a fresh target at normal speed. The cause of the first run's extra shot remains unconfirmed.
- [Pip's two-night run](../Saved/Checks/BondTrials-20261221-080250-343/game.log) passed Guard, Mira's bell, remapping, Scout, Trail Nose, Holdfast and the spending limit. The [six training images](../Saved/Checks/BondTrials-20261221-080250-343/Bond) record decisions over both nights.

- The extracted **unchanged** game passed uncapped control runs at [4K](../Saved/Checks/ControlsUHD28-20261221-075225-374/game.log) and [720p](../Saved/Checks/ControlsHD28-20261221-075259-341/game.log). These used the legacy training layout. [In-game 4K captures](../Saved/Checks/ControlsUHD28-20261221-075225-374/Watch) show the original arch in that mode. The regular [first night](../Saved/Checks/FerryTrials-20261221-073713-451/Survival/33-FirstNight.png) takes place on an open road. Both control tests exercised bonding, Guard, aiming, firing, reloading, sprint, jump, landing, crouch and stand.
- [Pip, magic and supplies](../Saved/Checks/DawnTrialsWrite-20261221-075053-087/game.log) were [recovered in a new process](../Saved/Checks/DawnTrialsRead-20261221-075150-313/game.log) on day two. [Will's penny](../Saved/Checks/PenniesTrials-20261221-075253-691/game.log) spent charges once and chilled an attacker after training ice. The [three enemy families](../Saved/Checks/GaitTrials-20261221-075204-904/Gaits) completed 1,800 simulation frames with 24 images at 1440p.
- Additional local co-op checks confirmed [one reward per worksite](../Saved/Checks/HarvestNet-20261221-135048-599/evidence.json), [one horn on the shared mail route](../Saved/Checks/PickupNet-20261221-135128-208/evidence.json) and [the dawn transition](../Saved/Checks/DawnNet-20261221-135244-811/evidence.json) with 205 client snapshots.
- [Bram's boot and Pip's trail](../Saved/Checks/BramTrials-20261221-075519-305/game.log), [Car Six](../Saved/Checks/SixTrials-20261221-075556-727/game.log) and [the backwater mail route](../Saved/Checks/MailTrials-20261221-075641-170/game.log) passed. The runs covered an optional choice, four memories, a ticket fitting, a journal update and the two visited places on the chart.
- [Practice coat recordings](../Saved/Checks/YardSoloTrials-20261221-075747-876/game.log) gave 32 body, 48 head, 64 weak point and 32 leg damage, 40 with a fire spell and 76 with the axe. The coat awards no training. Real foes can also be slowed by a leg hit.

- [Watch the 7.68-second film](Previews/Final.mp4) from the extracted 0.4.28 game. The 461 consecutive frames were sampled at a fixed 60 Hz and decoded at 1920 × 1080 with no sound. The [motion study](../Saved/Checks/MotionTrials-20261221-074127-333/game.log) recorded 5.943 cm of hand travel and 10.016 cm of muzzle travel vertically during sprint. The in-game frame rate is independent of the recording.
- [Nineteen optic views](../Saved/Checks/LensTrials-20261221-074322-663/Gallery) at 2560 × 1440 showed a centered dot on all twelve fitted guns and two additional HUD modes. Iron, hip, reload, sprint and switching views had no dot. [Measured red pixels](../Saved/Checks/LensTrials-20261221-074322-663/Optics.csv) were 36 in each positive case and zero in each negative case.
- The [full solo game](../Saved/Checks/TrialsSolo-20261221-073830-092/game.log) passed all six nights with 44 and 58 kills across two settlements, three broadcasts and a restart. [24 images](../Saved/Checks/TrialsSolo-20261221-073830-092/ContinueWatch) follow the journey. The two-player run ended with 65 and 69 kills.
- [Jo's song](../Saved/Checks/SupperNet-20261221-134322-772/evidence.json) covered one shortfall in range. [Assist rewards](../Saved/Checks/SupportNet-20261221-134423-020/evidence.json) paid the helping keeper 1 XP and gave none for the next idle watch. [Farming](../Saved/Checks/GardenNet-20261221-134617-014/evidence.json) increased regeneration from two to three light per second, reset at dawn and reduced a gate hit.
- [Four landscapes](../Saved/Checks/TerrainTrials-20261221-074643-522/Gallery) produced 24 4K captures. [Streaming data](../Saved/Checks/TerrainTrials-20261221-074643-522/Residency.csv) shows 30 textures, 14 BC5 and 16 BC7. All were 4096 × 4096 with 13 levels. At the end, 22 had the highest mip resident, two had 12 levels and six had seven.

## Performance in the extracted ZIP

Measured on this RTX 5090 with no frame cap or VSync, 100% screen percentage, no sound and an offscreen viewport. Each scene had four seconds of warm-up and twelve seconds of sampling. Windows measured dedicated memory for the tested game process. Interim03 remained running. [4K data](../Saved/Checks/Performance/20261221-134802-317/overview.csv) · [1080p data](../Saved/Checks/Performance/20261221-134925-704/overview.csv)

| Scene | 4K median FPS | 4K 5th percentile FPS | 4K 95th percentile frame time | 4K peak MiB | 1080p median FPS | 1080p peak MiB |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Mercy town | 136.2 | 117.0 | 8.55 ms | 2316.7 | 124.3 | 1341.8 |
| Boreal squall | 171.3 | 122.9 | 8.13 ms | 2412.7 | 179.7 | 1437.9 |
| Storm defence | 96.6 | 79.0 | 12.66 ms | 2412.7 | 95.0 | 1440.9 |
| Bracken fire | 159.8 | 109.9 | 9.10 ms | 2414.2 | 227.0 | 1441.5 |

The storm's median GPU time fell from 6.27 to 2.79 ms at 1080p, with little change in overall FPS. Town was also faster in this short 4K sample than in the 1080p run. Other work and run-to-run differences matter here. A longer visible session with other PCs is still needed to judge frame pacing and online performance. These numbers do not establish a minimum PC specification.

## Display and test limitations

[Thirty 4096 × 4096 maps](MorningMaterials.md) were generated from local material and foliage recipes. The textures are separate from the screen resolution. The package defaults to desktop borderless, 100% scale, VSync off and no FPS limit. Choose **Options → R** for Borderless desktop on a 4K display or a smaller window. **F** cycles the limit. Press **Enter** to apply.

The old Interim03 window was DPI-virtualized. [Windows queried the new process](../Saved/Checks/NativeDesktop28-20261221-073621-736/process-dpi.json) as per-monitor aware. [Its startup log](../Saved/Checks/NativeDesktop28-20261221-073621-736/game.log) identifies the primary screen at 3840 × 2160. Unreal's offscreen window without resolution flags was 1280 × 720. Successful explicit 4K captures confirm rendering and HUD placement at that size. A visible launch on the user's mixed-DPI desktop was left untested.

The local launcher uses first-launch defaults. Its offscreen test profile was archived under Saved/Checks. The ZIP has no test profile. The packaged Unreal automation log reports a missing HTML template. Its JSON results contain all 314 successful cases and the process exited with code 0.

The uncapped offscreen menu test failed at its final check without naming the assertion. The same package passed at [60 FPS](../Saved/Checks/NativeDesktop28At60-20261221-073718-654/game.log). The test held each movement key for just one render frame, short enough to miss the 60 Hz physics step. A [post-package diagnostic](../Saved/Checks/NativeProbe28-20261221-074113-295/game.log) held each key for at least six steps. The old key left the player at 1.70 m and the remapped key moved the player to 1.96 m. The diagnostic passed uncapped. The ZIP retains the original test.

Repeated uncapped tests on the diagnostic build passed at [1280 × 720](../Saved/Checks/ProbeHD28-20261221-074538-304/game.log) and [3840 × 2160](../Saved/Checks/ProbeUHD28-20261221-074516-047/game.log). Both recorded the expected viewport and 100 ms key holds.

This remains a stylized prototype. The reviewed reload showed no obvious pass-through, but the swap happens below the frame and the firing hand is partly hidden. The checks cannot rule out contact problems across all camera angles. Combat sounds are synthesized. Full character rigs, individual voices, deeper relationships and skills, streamed regions, a complete campaign and long-term multiplayer saves remain open. See the [development list](LastwatchRoadmap.md).
