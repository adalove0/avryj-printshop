# Centered taper validation and candidate serialized gradient extent

2026-11-28. Base e82cc8a. Ada supplied `current(1).png` after the centered
SHA-256: `81fde32a15ee126d6602aa6c4f2efc179a3cef98449b992e55f29ee131fb114d`.
preset 59 taper revision. The 1350x1800 PNG differs from the previous native
render `current.png` in 68,543 pixels (2.8207%), inclusive bounds
x=878..1349, y=808..1195. No changes outside that bounding rectangle. This
is visual evidence of a new native render, not a new CTest report.

## Centered taper

For diagnostic comparison only, resize both PNGs to the artist JPEG size
1536x2048 (bicubic), undo object rotation using OpenCV at (1259.04,1136.78)
with angle -17.5374 degrees, crop x=900..1535, y=940..1359. The centered
version aligns better vertically, particularly left-hand letters. For
example, the first isolated candidate dark glyph region (threshold max RGB
<65) changes bbox center from y=280.5 to 196.0 in the crop, close to the
artist's left connected S/O region center y=194.5. The next candidate region
moves from y=263 to y=194. The regions are not equivalent contours, and JPEG
and resampling affect edge detection. Do not treat these as precise glyph
metrics. No other taper change proposed in this revision.

Remaining differences: original left face begins farther right, face has
more colored interior relative to outline, narrower horizontal footprint
and lower maximum height; extrusion extends farther left. The right edge
is clipped in both images. Hypothesis: the current renderer fits the glyphs
to the full saved object rectangle even though the rectangle may include
effect bounds. Investigate the actual face/effect allocation rather than
independently shifting every glyph or hardcoding a new size. Extrusion depth,
face weight, taper magnitude, and secondary gradient mapping remain open.

## Serialized extent candidate

The float immediately after the decoded primary gradient angle,
`Head+fontEnd+0x52` (visible SO COOL absolute Head+0x9c), is positive and
finite for all seven gradient-bearing allocated headline records in the
95-document corpus. See `tools/probe_headline_span.py` and inventory.
All are 0.897..0.984 of the projected VIEW rectangle. The two cigarette
variants and two accidental-headline specimens are not independent controls.

| specimen | candidate span (VIEW units) | rectangle projection (VIEW units) |
|---|---:|---:|
| visible SO COOL | 3688.97583 | 4113.09925 |
| unused SO COOL | 3995.86450 | 4353.51553 |
| accidental abc headline | 8949.83887 | 9406.21773 |
| CONSUME | 10196 | 10366.40039 |

Using the previously observed VIEW-to-scene unit conversion of 1.25 and
artist canvas width / scene canvas width (1536/13499), the visible SO COOL
candidate predicts 524.693 px. Previous fitted artist gradient span was
521.496 px, previous native projection 585.553 px. Relative disagreement
would drop from 12.28% to 0.61% (relative to measured artist span). This is
strong evidence for the candidate field, not proof across all headline types.

Implementation: decode the unaligned float alongside primary gradient angle,
convert by 1.25, preserve center and angle, fall back to projected bounds if
nonpositive, nonfinite, or implausibly far outside the bounds scale. The
broad 1/16..16 projection guard is defensive, not a decoded format rule.
Unlike the angle correction, CONSUME now intentionally changes (candidate
span is 1.64% shorter than previous box projection), and needs its own
visual check. No change to face, taper, extrusion, ordinary text or path
rendering. Native tests cover recorded and fallback spans; not executed here.

Next: rebuild/CTest; run render_regression.py and send both current images.
No new original Print Shop files requested. Preserve artist JPEG privately.
