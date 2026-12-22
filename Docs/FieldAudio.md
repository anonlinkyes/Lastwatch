# Recorded sound in Mercy

Lastwatch 0.4.30 uses original procedural audio and edited field recordings from [The Free Firearm Sound Effects Library](https://archive.org/details/the-free-firearm-sound-effects-library-by-still-north-media). Still North Media released this library under [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/). The recording team included Ben Jaszczak, Brian Nelson, Kevin Heras and Matthew Nanney. The archive [metadata and license](https://archive.org/metadata/the-free-firearm-sound-effects-library-by-still-north-media) and its master sheet identify the source files.

Only the authored 48 kHz mono WAV at `Content/Sounds/MercyField.wav` goes into the build. The raw files, third-party programs and listening tests stay local. The game reads the bank once, mixes the weapon and listener in stereo, and uses the existing sound effects volume setting.

|Raw master IDs|Recording|Use in Lastwatch|
|---|---|---|
|I_20|Marlin 336, .30-30, near|Two distinct rifle attacks|
|C_25|7.62×39 rifle, near|Three attacks for the alternate chambering|
|X_39|9 mm Walther PPQ, near|Three pistol attacks|
|G_25|9 mm Carl Gustav M45, near|Three short submachine gun reports|
|O_19|12 gauge Benelli Nova, near|Two shotgun attacks|
|A_3, A_4|1911 magazine removal and insertion|Release and seating contacts|
|I_2, I_4|Marlin lever, down and up|Travel and return of the action|
|X_15|Walther slide release|The forward catch|
|I_15, I_16|Marlin, mid and far microphones|Four exterior returns with the initial wavefront cut|

These are sound design layers for fictional weapons. The .308 receiver combines a .30-30 microphone take with the game's .308 pressure model. The barrel changes, weather, materials and spatial response still come from the game. The original recordings alone do not represent every weapon, chambering or barrel.

## Rebuilding the bank

1. Use the master sheet in the archive to find the twelve WAV files in `Raw Master Tracks.zip`. Put those WAVs in `Saved/Tools/CC0` with the original IDs as filenames, such as `I_20.wav`.
2. Run `Tools/CutFoley.py` from the project root using Python with NumPy. It verifies the raw CRCs, decodes the 192 kHz 24-bit PCM, isolates the contacts, filters for downsampling and trims fades. It replaces only the generated sound bank.
3. Run the Unreal gameplay suite. The Market check requires the bank. Look for `LASTWATCH FIELD AUDIO loaded reports=13 actions=6 returns=4` in an audio-enabled game or in the audio tests. The default fallback after a missing or damaged header is the synthesized weapon.
4. Listen to `HandsAtWork.wav`, `BoreComparison.wav`, `FieldReports.wav` and `RapidFire.wav` under `Saved/Checks/Audio`. These are deterministic test mixes. A device, a real network and a full combat soundscape can behave differently.
