# Native gradient validation and centered taper hypothesis

2026-11-28. Base 6d4ad2a. User provided `current.png`, SHA-256
`47eaef0020c57793620909fefbc6aeb4e6dba7c90d573005463cb216bccc0fa2`,
1350x1800 RGB after gradient correction. Compare decoded RGB to the exact
`build/visual-regression/cigarettes/current.png` in earlier
`avryj-fidelity-evidence.zip`: 7,653 of 2,430,000 pixels differ (0.31494%),
inclusive bounds x=926..1349, y=855..1184. All changes in headline region.
This is image evidence, not a separately supplied CTest report.

## Gradient validation

Resize current to artist JPEG size 1536x2048, bicubic; crop (950,880) to
(1536,1430), and add 45px white header as with previous detail probe.
Use existing `tools/probe_headline_gradient.py` fit() with manually selected
candidate component IDs [2,4,8,10,16,17,23,24,25,26,28] from the resized crop
(these are crop-specific, not general classification). 2,811 accepted
samples, angle +27.46635 degrees, span 585.553px, median absolute t residual
0.0003804. Artist +27.80051 degrees, span 521.496px, previous candidate
-62.54784 degrees. This verifies the intended sign change. Do not alter the
span merely to fit one artwork. Source images and diagnostic crop private.

## Preset 59 taper centerline

Current unrotated box (8792,8628)-(13338,11353), rotation -17.5374 degrees
in screen space. Map to the artist size using 1536/13499, undo rotation
using OpenCV getRotationMatrix2D at the box center (1259.04,1136.78), angle
-17.5374 degrees, then crop x=900..1535, y=940..1359. The approximate center
line in this crop is y=196.78. Image edge clips the far right; exclude it.
The artist shows roughly centered expansion, while the native candidate
has a fixed lower edge. As supporting measurements, threshold max RGB<65
and inspect connected black components in the crop:

| component | artist bbox center y | candidate bbox center y |
|---|---:|---:|
| left S/O (artist connected) | 194.5 | S 280.5; O 263.0 |
| right C/O/O/L (artist connected) | 196.5 | C 236.5; O 227.5; O 211.5 |

These are bounding boxes of dark connected regions, not precise glyph
metrics or proof of the stored preset definition. The original outline
and face weights differ, as do glyph widths; do not infer a precise scale
ramp from these numbers alone. The centerline agreement supports replacing
bottom anchoring with center anchoring for the existing approximate preset
59 mapping. Keep the same 0.40+0.60*u height ramp for isolation. This moves
left glyphs upward while preserving their height and right-side full scale.
No change to rotation, gradient span, font selection, stroke or extrusion.
No other preset or ordinary text warp changes.

## Next validation

Rebuild/CTest and render cigarettes again. Compare to corrected-gradient
candidate and artist reference. Check fixed centerline, face spacing,
remaining vertical proportions, black outline versus colored fill, and
extrusion depth/continuity. CONSUME should be unchanged by construction;
verify independently. C++ compilation is unavailable in assistant runtime
(Qt6/libgsf development libraries absent); tests added but not run here.
