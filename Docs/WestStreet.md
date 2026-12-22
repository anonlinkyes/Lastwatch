# West Street playtest · 0.4.30

The public Field Trials ZIP still contains 0.4.28. Use matching executables for co-op. The wider coordinate range changes what a client can accept on the wire, so the project version has moved forward.

## A ten-minute walk through Mercy

1. Start **New Game → Town start** with seed **1048**. Turn away from the gate. Go around the beacon and walk west toward the bronze bell and timber gables.
2. Walk the boardwalk and both side aisles. Listen for the change to hollow footsteps, then move toward a fan. Look back toward the market from the bell. Three strings of pennants, six signs and four fans have separate motion. Watch for the two circles on the bell and the matching mark on the back of the glove.
3. Press **I** to inspect the equipped weapon. Try interrupting with aim, attack, sprint, reload and a swap. Either scroll direction or **Q** selects the other slot. The inspect and swap keys can be changed in Options. The scroll shortcuts are independent of the key.
4. Fire a partial magazine, then a complete one. Listen for the release, the pack seating and the forward stop. Check the starter rifle's hand at the edge of the cassette. Try a long barrel, then a short one. [Recorded sound notes](FieldAudio.md) describe the original microphones and the fictional weapon mix.
5. Switch to the axe. Check the reversed hand positions on the handle while swinging. Move toward the gate and start the night with **N**. Listen for loose stones before a creature clears the road. A fully buried body cannot take direct fire. Lead an alert enemy toward the west fence to check pursuit.

## Scope

Mercy's autumn layout extends from 37 to 51 metres along the town axis. Six near buildings and twelve second-row houses fill out the settlement. They are exterior scenery. The original workshops and NPC services are still the functional ones. The western survey cells extend to the new rail, preserving existing discovery bits. The other layouts retain their earlier bounds.

The new pieces of flying debris use a pool of up to 24 local physics bodies with continuous collision detection. They collide with the ground and have no authority over damage or aim. Seeded enemies rise along their world approach. This does not add a persistent population simulation. The classic wave mode still has its portal.

## Reproducing the checks

- Run `.\Lastwatch.ps1 Test` and `.\Tests\Run.ps1`. The Workshop checks exercise the new boundary, pursuit, peer positions, the weapon pivots and the new sound events.
- Add `-NoSteam -unattended -RenderOffScreen -NoVSync -WatchMotionStudy -MotionVillage -WatchWorkshop` to a Development build. Look for `LASTWATCH WORKSHOP PASS checks=1023` and the frames in `Saved/Screenshots/Workshop`. Use `-WatchFeed`, `-WatchHandling` or `-WatchCatch` in place of `-WatchWorkshop` for the other capture passes.
- See [frame-pacing checks](FramePacing.md) for the 144 Hz movement drill, pipeline capture and loopback network checks. Same-PC sessions cannot establish that a remote Steam friend can join.

## Art source

The two native static meshes under `Content/Art/Morning` are sufficient for normal builds. To regenerate from an empty asset path, run Blender 4.5 with `--background --factory-startup --python-exit-code 1 --python Tools/BlenderWorkshop.py` from the project root. This writes an editable scene and two evaluated mesh files in `Saved/Workshop`. Run the UE editor with the project, `-unattended -NoSteam -NullRHI -WatchBakeBlender -ExecCmds="Automation RunTests Lastwatch.Workshop.BakeBlender;SoftQuit"`. The explicit bake checks closed edges, preserves authored normals and material slots, and skips existing assets. The editable scene, raw takes and external programs stay outside the packaged game.
