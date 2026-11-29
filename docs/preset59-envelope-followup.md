# Native4 validation and preset 59 envelope candidate

2026-11-29. User supplied `headline-lab-native(4).zip` and `current(8).png`.
Provenance HEAD 3b210a8329c40ccfec4aa36fb0cd622d4dfe651b, tree
17bbf0e6c565512e4c4ab7f849d77b1c729d8b13, tracked modifications to handoff,
text renderer, outputtest and lab script. All four reported source hashes
match the checkpoint with the outline-scale patch applied. 47/47 native
exports and diagnostics succeeded; no new CTest stdout supplied. Reconstructed
local baseline is the patched tree, not a claim about the user's new HEAD.

`text-outline-scale-native4.json`: XP / native3 / native4 equivalent inset
medium 2.50/2.90/2.45 px; arch 2.55/2.90/2.45; stretch 6.05/4.60/6.05.
Blue fractions .6384/.5947/.6590; .5382/.4898/.5705; .5510/.6629/.5583.
40 of 47 decoded native PNG arrays unchanged from native3; changed controls
are to02, to04 and tw00–04. Current cigarette render changes 50639 pixels
from current(6), none in x>=910,y=840..1199. Keep relative outline model.
Equivalent inset is a threshold/coverage proxy, not exact physical width.

## Preset 59

User reports remaining SO COOL dimensions mismatch. Both supplied full
artwork images are private. Using prior unrotation/registration method,
black exterior contour of S/O group has height 149 artist vs 174 native;
rightmost visible L has approximate extent 273 vs 296 pixels (right edge
clipped). Centerline already close. Inner holes and glyph widths differ,
so do not infer font identity. Controlled preset 33 taper and combined depth
remain close: XP blue height 280 for hg05 and hg06, native 288 for both;
blue area 42512/39992 XP vs 43555/40805 native. Leave presets 32/33 and
absolute extrusion reservation unchanged.

`tools/probe_preset59.py` uses the full artist cigarette JPEG and current(8)
PNG, existing isotropic resampling and unrotation, crop-specific two largest
black connected components, filled exterior silhouettes (not color/ink IoU).
No horizontal re-registration or fit of centerline. Inverse raster remap
from current .40..1.00 centered ramp; grid endpoints step .01. Best .30.. .95,
IoU .86256 vs .81053 baseline. Raster stroke is warped along with face in
this probe; real renderer draws stroke after warp, so the new render may
not achieve this predicted score. This is a single-artwork calibration,
not an independently validated preset definition or font correction.

Candidate changes only preset 59 to centered .30.. .95, adds optional
maximum to taper helper preserving other callers and synthetic tests.
No horizontal layout, outline, gradient, or depth behavior changed. Do
not alter artist-specific coordinates in the production renderer; probe
coordinates are diagnostic only. Native build and visual acceptance pending.
Qt6 config not available in assistant runtime. Binary checker 142/142 and
lab/effect research tests pass. Next run CTest and render cigarette; all
47 isolated lab images should be identical to native4 because none uses 59.
If geometry remains ambiguous, a single isolated preset59 specimen would
be the decisive follow-up, but not requested now. Continue 17/0 edge,
4/1 depth and shadow research independently.
