# After Field Trials • source 0.4.29

**Keep everyone on [Field Trials 0.4.28](FieldTrialsResults.md) for the friends test.** The additions below are in the working project after that ZIP was sealed. They do not change any copy of 0.4.28. No second download is needed.

## What changed

- Options reports the drawable viewport and actual window mode above the proposed display setting. The footer shows the engine's networking version. The game respects explicit height and combined resolution overrides. The [Options capture](../Saved/Checks/Auto029-20261221-075814-552/Watch/Options.png) is from a virtual offscreen window. [Join](../Saved/Checks/Auto029-20261221-075814-552/Watch/Join.png) shows where to compare versions.
- After asking Windows to copy the Steam locator the host sees a reminder to verify **LW4-**. Windows can decline a clipboard request. The game no longer promises that it succeeded. The timeout message now recommends **J, V** to retry an open watch. A new test checks host recovery, version mismatch in both directions and menu actions with no live account or clipboard interaction.
- The Mercy Repeater has a mechanical pointer on its cassette. Twelve intervals let the keeper distinguish a full load from eleven rounds even with the overlay hidden. It rides with the magazine, moves when the bolt opens and returns full at the hidden handoff. Its four visible case heads remain independent. The journal bar can obscure part of the scale at hip level. Aiming gives the clearest view.
- The book separates key numbers from learned counts and clarifies when Cast and Cycle work. The road takes the selected spell into account. The yard explains the direct-damage limit and health price. See [Blood in the book](../Saved/Checks/Book029-20261221-075853-922/Arts/05-Blood.png) and [the shooting lane](../Saved/Checks/Coat029-20261221-080103-612/Yard/01-Line.png).
- **Power** and **Handling** are consistent across prompts. Prior bindings still load under their original saved names. Pip's training guidance counts both spent and saved points toward the three-point cap. It now covers the second settlement and its relays.

## Verification

The 0.4.29 work used a separate local staging directory with Steam disabled. No invite or remote session took place.

| Check | Evidence |
| --- | --- |
| Menus and gameplay | [Launcher](../Saved/Checks/Auto029-20261221-075814-552/game.log), [spellbook](../Saved/Checks/Book029-20261221-075853-922/game.log), [coat](../Saved/Checks/Coat029-20261221-080103-612/game.log) and [first night](../Saved/Checks/Tutorial029-20261221-080128-870/game.log) passed in the first staging run. These runs preceded the final pointer separation. |
| Mechanical indicator | The [initial gauge study](../Saved/Checks/Cassette029-20261221-075811-125/Scale.png) showed thirteen positions in ADS. The [empty reload check](../Saved/Checks/Feed029-20261221-075847-430/game.log) then counted the pointer as an extra case. The pointer now has a dedicated component. The test verifies that it stays on the tray and still independently requires four, three, two, one and zero actual cases. |
| Rebuild | The [corrected editor](../Saved/Checks/20261221-080150-720/Report/index.json) and [Windows stage](../Saved/Checks/VerifySuite029-20261221-080441-268/Report/index.json) each passed 317 tests. [42 portable checks](../Saved/Checks/20261221-080150-720/PortableTests.txt) passed as well. The [editor reload study](../Saved/Checks/Feed029FixEditor-20261221-080218-071/game.log) passed the complete empty reload with 12 flashes and 12 shots. |
| Windows reload | The [corrected Windows run](../Saved/Checks/TrayFinal029-20261221-080444-863/game.log) passed with [44 frames at 3840 × 2160](../Saved/Checks/TrayFinal029-20261221-080444-863/Load). The pointer stayed attached through 12 shots, the drop to zero visible cases, the tray swap and chambering. [Compare 16 frames](../Saved/Checks/ReloadReview-081101186.png). |

The corrected [Windows pointer study](../Saved/Checks/MeterFinal029-20261221-080737-560/game.log) captured [all thirteen positions](../Saved/Checks/MeterFinal029-20261221-080737-560/Scale.png) at 4K. [Measured pointer centers](../Saved/Checks/MeterFinal029-20261221-080737-560/Gauge.csv) moved 21.0 to 22.2 pixels per round in these staged aiming views.

## Last spell prompts

The final editor and Windows game compiled after the text changes. Winter signal now says it chills an enemy. The ice note names Signal arc and Arc rounds as the attacks that jump farther. Rolling thunder keeps its normal radius. These are wording corrections. No school or damage numbers changed.

[Five staged editor views](../Saved/Checks/FirstArts029-20261221-080930-472/Gallery) cover the road with Lamplight, Coal spark and Red thread, the blood price in the shooting yard and the Winter signal page. [The latest editor suite](../Saved/Checks/20261221-080847-212/Report/index.json) passed 317 tests. The earlier Windows verification above predates these final wording changes. No replacement ZIP was made.

The playtest is still a prototype. The visible desktop, Steam routing on a second PC and real-time speaker output remain open checks. The montage and controlled poses cannot establish perfect grip clearance at every angle.
