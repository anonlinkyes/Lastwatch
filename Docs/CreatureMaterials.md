# Creature surfaces

The three materials use local sculpt UVs and the existing `M_FrontierMorning` shader. Each pair contains a 4096 × 4096 pigment map with linear roughness in alpha and a tangent normal map. The pigment modulates the sculpture’s original tint. Reserve emissive light for separate gameplay cues.

| Pair | Surface detail | Example tint | Mean roughness |
| --- | --- | --- | --- |
| Husk | Ivory grain, pores and tapering age cracks | `#D1B488` | 0.705 |
| Brine | Submerged vessels, bruised folds and patches of damp skin | `#989968` | 0.493 |
| Cinder | Staggered plates, worn growth rings and blackened crevices | `#87413C` | 0.650 |

## Bake and check

Run from the project root using PowerShell 7 and the installed MSVC x64 compiler.

```powershell
.\Tools\MakeMaterials.ps1 -Hide -Threads 2
.\Tools\CheckHide.ps1
```

`-Hide` writes only the six creature masters under `Build/ArtSource`. The recipe evaluates the surface at native texel centers. Wrapped Sobel derivatives generate relief across both UV borders.

The check reads all six maps, validates tangent lengths, coating variation, adjacent texel contrast and both wrap boundaries. A wrap ratio near 1 means the border gradient resembles an interior texel step. Inspect `Saved/Checks/Hide/{Husk,Brine,Cinder}.png` for the raw tile shifted half a period on each axis, an approximation of the tinted surface in grazing light, and a 1:1 center crop. Verify the final appearance on moving meshes in Unreal.

## Import

Run `Tools/BuildHide.py` with Unreal’s Python commandlet. It preflights the masters and imports missing textures into `/Game/Art/Morning`. Existing source images are preserved on rerun. Use Unreal’s Reimport for a deliberate recipe update.

For each family, assign `T_<family>_CR` to `Pigment` and `T_<family>_N` to `Relief`. Color uses sRGB BC7 with alpha and the normal uses linear BC5. Use wrapping address modes, local UVs and an integer `Pitch` where the mesh wraps once around a limb. A fractional repeat can reveal the join even when the tile is seamless.

## Appendix — first-person hands and weapons

The same shader accepts two equipment finishes. Both recipes evaluate all 4096 × 4096 texel centers. They use local UVs with `Pitch=1` so the wear stays on the moving part. Keep the underlying mesh tint and use the following settings as starting points.

| Pair | Example tint | Detail | Roughness | Metal |
| --- | --- | --- | --- | --- |
| Saddle | `#69402E`, `#824934` | 0.86 | 0.61 | 0 |
| Flint | `#303E48`, `#536167` | 0.92 | 0.41 | 0.63 |

**Saddle** follows a lathed glove from V=0 at the wrist or finger base to V=1 at the distal end. U=0.5 faces the back of the hand. The side welts around U=0.24 and U=0.76 carry recessed awl holes and twisted thread. Tapered knuckle folds and smoother contact patches leave the sculpted joints readable.

**Flint** places burnished patches at UV borders around a blued, pitted face. Map each broad receiver face once so the polish follows its physical edges. The interrupted bright cross on the shifted proof marks those four edges. Check highlights in motion on a reload and when aiming down the sights.

```powershell
.\Tools\MakeMaterials.ps1 -Gear -Threads 3
.\Tools\CheckHide.ps1 -Gear
```

The gear bake writes four masters to `Saved/Checks/GearSource`. The check also measures the two welts and compares edge polish to the rest of the steel. The reference bake measured mean roughness of 0.591 on Saddle, 0.414 on Flint and 0.298 along Flint’s edges. The proof sheets in `Saved/Checks/GearSamples` include a native-resolution crop along each detail.

Run `Tools/BuildGear.py` with the Unreal Python commandlet to import missing textures under `/Game/Art/Morning`. It uses the same `_CR` and `_N` settings as the creature textures. After clearing `Saved`, bake again before reimporting.
