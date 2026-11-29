# Artist reference, native font report and headline gradient research

2026-11-28. Based on `7a299cc`. Ada supplied the two native `--fonts` reports.
The primary faces match for all six objects. CONSUME background requests
Hanken Grotesk ExtraBold, weight 800, italic 0, pixelSize 450; matched raw
style ExtraBold. CONSUME headline requests BBH Bogle 600 italic 1, pixelSize
1000; raw style Regular. Cigarette titles record 0x4a and 0x58 request Comic
Sans MS 400 upright, pixelSize 3912 and 3719; paragraph 0x64 requests the same
at 450. SO COOL 0x90 requests Comic Sans MS 600 italic 1 at 1000; raw style
Regular. All report exactMatch=1 and rawValid=1. The two headline requests
may involve synthetic styling; the report does not prove equivalent glyph
outlines or fallback for every glyph. No changes to font selection here.

## Reference correction

Artist JPEG `SAVEARTSPACE - AVERY JOHNSON NUMBER 2.jpg`, SHA-256
`831b00d01b30f9a823444c9a70eb1d29bfbbd72b78849e7162f59ed4b33e9e2c`,
1536x2048. Compared to native render from prior evidence, registration reported
1516 matches, 1141 inliers, median residual 0.69 px; near-uniform scale.
Both arches look close, unlike XP. Artist JPEG is the preferred visual
reference; not an absolute-size or pixel-exact target. No new raw artist
assets committed. Preserve the original privately. The artist reference
confirms oval/card outlines and the principal remaining SO COOL discrepancies.

## Gradient angle measurement

`tools/probe_headline_gradient.py` takes the exact archived comparison crop
`avryj-artist-headline-detail.png` (SHA-256 in script and JSON). Left side is
an unscaled crop of the artist JPEG at (950,880), 586x550 px, plus the 45px
header. Right side is the corresponding registered candidate. Select manually
verified glyph face components bounded by dark outlines, erode 2 pixels,
project RGB values onto the stored six-stop piecewise-linear RGB ramp, discard
samples farther than 15 RGB units or near clamped endpoints, then fit a
robust affine ramp `t = a*x + b*y + c`. The component IDs are crop-specific;
not a general segmentation algorithm or a fidelity score. The measured ramp
parameters and residuals are in `headline-gradient-fit.json`.

| | Artist | Previous candidate |
|---|---:|---:|
| accepted pixel samples | 18417 | 3613 |
| angle (screen Y-down) | +27.80 deg | -62.55 deg |
| unit gradient span | 521.50 px | 585.64 px |
| median absolute t residual | 0.00298 | 0.00030 |

Stored local angle is +45 degrees; scene rotation is -17.5374 degrees.
Using local `(cos(theta), +sin(theta))` predicts +27.4626 degrees, within
0.34 degrees of the artist fit. Prior `(cos(theta), -sin(theta))` predicts
-62.5374, matching the old renderer. The difference is approximately 90.35
degrees. This is strong evidence for correcting the **headline fill** direction
without altering the separately stored extrusion direction or Path gradients.
CONSUME has a zero angle and is unaffected by the sign change. Both fitted
ramps approximately center at the saved object center. The artist span is
10.95% shorter; the face/effect bounds and extent model remain unknown. Do not
hardcode a per-artwork width correction. JPEG and resampling affect the color
fit; residuals are gradient-position residuals, not whole-image errors.

## Implementation and verification gates

Extract the existing gradient builder into a shared private helper, change
only the sine sign, retain stop ordering and projected extent, and add native
tests for 0, +45 and -45 degrees. This is a narrowly justified candidate fix,
not a claim of full WordArt fidelity. No changes to text outlines, font styles,
arch, preset 59 taper, extrusion, printing or export geometry. Native C++
compilation and re-rendering are still needed. Run CMake/CTest and the existing
visual regression script; inspect headline colors against the artist JPEG,
require CONSUME unchanged relative to v3, and compare the rest of the
cigarette composition to the latest native evidence. A warning remains for
provisional headline mapping/extent. No new XP fixture requested.
