# Lastwatch 0.4.31 · Mercy workshop

This local Windows playtest introduces the new first-person Mercy Repeater, a smaller in-game HUD and rain fronts. The village still uses the West Street layout from 0.4.30. Shop interiors, the next movement and collision pass, and creature rigs are separate work.

## Play the demonstration

From the Windows folder, run Lastwatch.exe. Use the same version on each PC. For a private offline launch, run Lastwatch.exe -NoSteam from the Windows folder.

1. Choose **New Game → Town start**, seed **1048**. The opening story route also works if you prefer to find the rifle yourself.
2. Press **I** while standing still to inspect the repeater. Walk into sunlight to see the carved stock, salvaged station enamel and twin-ring stitching.
3. Fire, press **R**, then watch the support hand withdraw the cassette, return along the guide and take the fore-end. The individual cartridges still track the amount of ammunition left.
4. Hold **Left Shift** while moving, release and aim. Press **Q** or scroll to switch to the axe and back. Look for the two hands to meet the rifle as it comes up.
5. Compare the sky before a rain front and while it is raining. The weather varies with time and the seed.

The new skeletal animation applies to the starter rifle. Other weapons share the draw movement and continue to use their earlier hand models.

## Authoring

The source is in Tools/Foundry. In a fresh checkout, build the editor and run the Lastwatch.Foundry.Reference automation test with -WatchFoundry -unattended -RenderOffScreen -NoSteam. From the project root, run Blender 4.5 in background mode with --factory-startup --disable-autoexec --python-exit-code 1 --python Tools/Foundry/Export.py. This writes a local editable scene to Saved/Foundry/MercyFirstPerson.blend and exports the skinned mesh, modular rifle and motion samples to Saved/Foundry. Keep a separate copy of any hand-edited Blender scene before regenerating.

The editor-only Lastwatch.Foundry.Bake test requires the same flags and an empty Content/Art/Foundry destination. Keep the existing assets backed up when regenerating. The cooked game uses native Unreal skeletal meshes and animation sequences. Blender is not required to play.
