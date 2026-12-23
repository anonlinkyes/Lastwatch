# Lastwatch

A first-person, cooperative Unreal Engine 5 village-defense prototype for Windows. *Lastwatch* is a working name. The [design reference](Docs/Concept.md) keeps the wider RPG and the provisional ideas separate from the current six-night test.

## Play on Windows

**[Download Foundry 0.4.31 for Windows x64 · 1.15 GB](https://github.com/anonlinkyes/Lastwatch/releases/download/foundry-0.4.31/Lastwatch-0431-Foundry.zip)** · [Release notes and checksum](https://github.com/anonlinkyes/Lastwatch/releases/tag/foundry-0.4.31)

This public prerelease includes the Mercy Repeater, the smaller HUD and the new rain fronts. The expanded market, character rigs and revised reloads are in [source version 0.4.32](Docs/Foundry32.md).

1. Right-click `Lastwatch-0431-Foundry.zip` and choose **Extract All**. Keep the extracted folders together.
2. Open **Windows** and double-click **Lastwatch.exe** beside Engine and Lastwatch. No Unreal Editor or GitHub account is required.
3. Choose **New Game → Begin story** for the solo tutorial or **Town start** to begin armed. Press **Tab** for the field guide.

Use Windows 10 or 11 x64, DirectX 12, a keyboard and mouse, and 4 GB free for extraction. This is an unsigned development build. The [Windows guide](Docs/Foundry31.txt) covers controls, offline play and the included Visual C++ runtime.

For [Steam co-op](Docs/OnlinePlay.md), everyone needs the same build. Remote play between PCs is still unverified. GitHub’s **Code → Download ZIP** and the automatic **Source code** archives contain the project for developers.

## Start from a checkout

**[Source version 0.4.33](Docs/Mercy33.md)** · [Foundry 0.4.32](Docs/Foundry32.md) · [First watch](Docs/FirstWatch.md) · [Spellbook](Docs/Spellbook.md) · [Co-op](Docs/OnlinePlay.md) · [Roadmap](Docs/LastwatchRoadmap.md)

Clone into a writable folder on Windows. The repository contains the C++ project, Unreal assets, four music tracks, tests and art generators. The Unreal Engine installation is separate. Use UE 5.9, Visual Studio 2022 Build Tools with MSVC v143 x64, the Windows SDK 10.0.26100, the .NET Framework 4.8 SDK and PowerShell 7.

```powershell
git clone --branch gameplay/foundry-hands-and-physics https://github.com/anonlinkyes/Lastwatch.git
Set-Location Lastwatch
.\Lastwatch.ps1 Check
.\Lastwatch.ps1 Test
.\Lastwatch.ps1 Play
```

**Test** builds the editor module and runs gameplay tests with Steam disabled. **Play** launches a game window. Select **New Game → Begin story** for the solo opening. The faster `.\Tests\Run.ps1` runs the standalone C++ checks without starting Unreal.

Before your first commit on another checkout, [set up the local config filter](Docs/SourceControl.md). This repository is public, so keep local credentials, Unreal's generated Android token and Steam join codes out of commits. The source art generators are included for regeneration. You can build directly from the imported assets in `Content`.

## Local playtests

The older Windows games, evidence logs, preview gallery and generated masters live on the original development PC. Links under `Builds`, `Saved`, `Build/ArtSource`, `Docs/Previews` and `Docs/MorningGallery.html` in the local notes require those files.

<details>
<summary>Local downloads and earlier playtest instructions</summary>

### Current morning playtest

[Lastwatch 0.4.28 for Windows](Builds/Lastwatch-04-FieldTrials.zip) · [Local launcher](Builds/FieldTrials04/Windows/Lastwatch.exe) · [First night](Docs/FirstWatch.md) · [Visual comparisons and sounds](Docs/MorningGallery.html)

The 1,147,586,377-byte ZIP passed extraction and startup checks on Dec 21 at 7:37 a.m. Central. Extract the complete archive and launch `Windows\Lastwatch.exe`. Keep everyone on this exact version. Steam between different PCs is unverified.

See the [Windows guide](Docs/FieldTrials04.txt), [magic and combinations](Docs/Spellbook.md), [playtest results](Docs/FieldTrialsResults.md) and [private co-op](Docs/OnlinePlay.md). The [0.4.27 fallback](Builds/Lastwatch-04-Morning.zip) and [0.3 interim](Builds/Lastwatch-03-Interim.zip) remain separate. The [earlier review](Docs/MorningProgress.md) records the progress between playtests.

The working source has moved to [0.4.29](Docs/AfterFieldTrials.md). It has additional local checks and UI changes. Use the 0.4.28 ZIP for the friends test.

### Archived 0.1 Windows build

The [0.1 ZIP](Builds/Lastwatch-Playtest-Win64.zip) contains the complete three-night village test. Right-click the ZIP in File Explorer, choose **Extract All**, then **Extract**. Open the new folder and double-click **Lastwatch.exe** beside **README.txt**. Keep the **Engine** and **Lastwatch** folders in place. A local copy is available at [Builds/Windows/Lastwatch.exe](Builds/Windows/Lastwatch.exe). The [included README](Builds/Windows/README.txt) covers prerequisites, controls and optional LAN commands.

The game defaults to uncapped rendering. See [display options](Builds/Display-options.txt) for explicit 4K, 1440p, 1080p and 60 FPS commands. This guide is separate from the 0.1 ZIP. Offscreen tests exercised all three resolutions. Each normal launch starts a separate solo session. Two instances passed a host and client test on one PC. Different computers and internet play are unverified.

### Archived 0.2 companion preview

Open the [separate 0.2 preview](Builds/CompanionPreview/Windows/Lastwatch.exe) to meet Pip, a fox with two training paths. Keep all players on the same build. Companion features are absent from the 0.1 ZIP.

- In daylight talk to Mira with **E**. Look down beside her, approach Pip and press **C**. One defender can bond with Pip at a time.
- Spend a point with **G** for Guard or **H** for Scout. Guard reduces each hit on the beacon by three damage per level. Scout gives the bonded defender four extra elemental charges per level at dusk. Both branches have two levels. The first bond grants one point, and each dawn together adds another.
- Earn Mira's bell by keeping the beacon undamaged for an entire bonded night and landing a direct weak-spot kill yourself. Repairs cannot undo damage for this challenge. The bell blocks the first beacon strike each subsequent night while Pip is bonded.
- If the bonded player leaves, someone else can bond during daylight. Pip keeps training and the bell for the party until restart or the last player leaves.

</details>

## Build from source

Use UE 5.9 from Epic, Visual Studio 2022 Build Tools with MSVC v143 x64, Windows SDK 10.0.26100, the .NET Framework 4.8 SDK and a writable project folder. The project uses local and original art, four Suno recordings and the engine Steam plugin. Solo play is available with -NoSteam.

Double-click **Play Lastwatch.cmd** to compile the current editor module and launch a solo window. The first Unreal build and shader preparation can take time. This developer launcher uses the editor executable. The packaged game runs independently of the editor.

<details>
<summary>First watch in the original 0.1 test (historical controls and damage)</summary>

1. Look right from spawn. Walk up to the golden Sunreed and press **E** to harvest four timber. The team shares this supply.
2. Go to Mira on the opposite side and press **E** for eight elemental charges and a clue about tonight's enemy. Every defender can talk to her once per day for charges.
3. Walk toward the stone arch. Each of the three gate foundations costs two timber to barricade. Spend twice on one for a stronger barricade, leaving another approach uncovered. You can reinforce during combat. A damaged beacon can consume the same supplies for repairs.
4. Press **N** when ready. A majority starts the night. Protect the beacon behind spawn. Use the compass to find anything that slips through.
5. Aim at the exposed glowing anatomy for triple damage. Skeletons have chest knots, the drowned have breathing sacs on the shoulder, and the horned wardens have a weak horn joint. The drowned give a charge and a warden gives two shared timber.
6. Earn a perk every five XP. Each point can go to shot damage or reload speed. A fallen player returns after five seconds while the battle continues. Recover at dawn and hold through night three.

| Input | Action |
| --- | --- |
| WASD and mouse | Move and look |
| Left mouse | Fire, hold for sustained fire |
| Right mouse | Hold to aim |
| R | Reload, also automatic at empty |
| 1 | FMJ with free reserve ammunition |
| 2 / 3 / 4 | Fire burns, frost slows, thunder arcs to nearby enemies |
| E | Use the nearest highlighted site |
| N | Toggle vote to start the night |
| Z / X | Spend one perk on damage or reload speed |
| Enter | Toggle restart vote after a win or loss |
| Alt+F4 | Close the game window |

</details>

## Local development multiplayer

One player hosts a listen server. The game has slots for up to nine additional players with matching builds. Tests cover up to ten separate processes on the same machine. A late joiner enters the current night. Loopback uses a fresh character. The Steam development path holds a guest's kit briefly in memory, pending remote verification. There is no saved campaign, account service, matchmaking, or host migration in this slice. The normal port is UDP 7777. No firewall or router changes are made by the project.

Run from PowerShell in this directory. On the host, run the first command. On each client, use the second with the host's LAN address. The loopback address shown is for a second instance on the same machine.

```powershell
& '.\Play Lastwatch.cmd' host
& '.\Play Lastwatch.cmd' join 127.0.0.1
```

## Build and checks

Use PowerShell 7 for the developer scripts. The double-click and LAN launch commands above work independently of PowerShell script execution settings.

```powershell
.\Lastwatch.ps1 Check
.\Lastwatch.ps1 Build
.\Lastwatch.ps1 Test
.\Lastwatch.ps1 Controls
.\Lastwatch.ps1 Visual
.\Lastwatch.ps1 NetTest -Port 17777
.\Tools\CheckPackaged.ps1 -Height 2160 -FrameCap 60
.\Lastwatch.ps1 Play
.\Lastwatch.ps1 Editor
```

The script looks for Epic's installation list, the user's Epic Games folder and standard locations on C:. Pass `-EngineRoot 'C:\Program Files\Epic Games\UE_5.9'` to specify a different folder. The project targets UE 5.9. The build uses three parallel actions by default. Adjust with `-Jobs`.

- **Check** only looks for an installed engine and a compiled module.
- **Build** invokes UnrealBuildTool for LastwatchEditor, Win64, Development.
- **Test** runs the gameplay suite via [Unreal Automation](https://dev.epicgames.com/documentation/en-us/unreal-engine/run-automation-tests-in-unreal-engine). Reports and logs go to `Saved/Checks`.
- **Controls** exercises the input path without rendering. **Visual** repeats this offscreen and captures gameplay frames in `Saved/Screenshots/Watch`.
- **CheckPackaged** runs the packaged launcher with offscreen controls and a loopback host/client check. Pass `-Folder` for another extraction, `-VisualOnly` to skip networking or `-NetworkOnly` to skip rendering. The test frame limit never changes the ZIP.
- **NetTest** starts two hidden, silent Unreal instances on loopback only. The remote client must move, harvest, vote and score a kill. Both peers must see that kill. These tests use the null renderer, so they cannot verify visual quality, audio, mouse feel or GPU performance.
- **Play** and **Editor** open interactive windows. The world is built at play time on the empty engine Entry map. In the editor, press Play to see the village.

For fast logic checks without starting Unreal, run `.\Tests\Run.ps1` in PowerShell 7. This compiles the same C++ rules and packet codec with MSVC. Use `-Compiler` with a GCC executable to test another compiler. These checks do not require or exercise Unreal networking.

## Project layout

- `WatchGame` owns combat, economy, movement, enemy searches, rewards, majority votes and interactions.
- `WatchMode`, `WatchState`, `WatchPacket` and `WatchController` assign slots, run authoritative fixed-step simulation, replicate snapshots, collect input and drive the first-person camera.
- `WorldArt`, `WatchScene`, `WatchAudio` and `WatchHUD` draw the frontier village using instanced engine primitives, animate the actors and rifle, synthesize effects and display objectives.
- `Source/Lastwatch/Private/Tests` contains scenarios shared between the command-line rules checks and Unreal Automation.

### Manual playtest

Check mouse direction and sensitivity, ADS alignment, the absence of visible weak-spot indicators and the damage difference between body and head hits at the practice coat, audio levels and enemy compass direction. Compare the timber, gates, votes and beacon on host and client after a late join. Try one loss, one victory, and restart from each. This matters even after automated checks pass.
