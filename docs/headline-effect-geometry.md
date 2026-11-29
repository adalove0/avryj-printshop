# Headline extrusion geometry: observations and controlled fixture request

Base f4df1f9; 2026-11-29. No production renderer changes in this revision.

## New binary observations

The independent `tools/probe_headline_effect_geometry.py` walks unique SIG
files by SHA-256, inventories the Head secondary effect and VIEW dimensions,
and distinguishes scene-referenced from allocated but unused records.
`docs/headline-effect-geometry-inventory.json` records the current corpus.
The 13 allocated headline records include four mode-1/5 records (two copies
of each SO COOL editing state in the two cigarette variants); only two of
those four are scene-referenced, and they contain the same visible headline.
Do not interpret them as four independent experiments.

Relative to the secondary effect block (after the secondary fill):

| offset | observed field |
|---|---|
| 0x00/0x02 | two u16 mode values |
| 0x04/0x06 | signed i16 X/Y pair |
| 0x08 | little-endian double, candidate parameter |
| 0x24/0x26 | repeated signed i16 X/Y pair |
| 0x28 | second little-endian double |

The pairs match in all 13 records; the doubles match in six, including all
four mode-1/5 records. In the seven mode-0/0 records the first double is 0.5
and the second is approximately 0.9. The two accidental-headline records
(mode 6/1) have both doubles equal to 0.25. This is not enough to assign a
meaning such as depth, opacity, or perspective to either double.

| SO COOL state | VIEW W x H | raw X/Y | doubles | VIEW angle |
|---|---|---|---|---|
| 0x8d, unused | 4839.2 x 1317.6 | -999,-749 | .25/.25 | 143.1385 deg |
| 0x90, visible | 3636.8 x 2180.0 | -1413,0 | .125/.125 | -180 deg |

The stored angle agrees with `atan2(-rawY, rawX)` to better than 0.001 deg
in both states. The current renderer negates raw Y for the paint offset;
the visible record cannot distinguish sign because Y is zero. The vector
lengths are 1248.60 and 1413.00. The present Q15 scaling has no empirical
basis. The doubles change at the same time as rotation, dimensions, raw
vectors and the secondary fill, so correlation is not causation.

The known gradient extent is smaller than the projected VIEW rectangle by
357.65 and 424.12 VIEW units respectively. A face smaller than the overall
combined effect could explain some of that deficit, but so could other
headline margins, outlines or transform rules. Do not substitute the
projection deficit directly for an extrusion depth. The same probe logs
two raw integer coordinates adjacent to the primary angle, without assigning
semantics.

## Targeted XP session (prioritize the first four)

Create a new blank Letter project with one headline, ideally `HOOH` in an
installed, ordinary font (Comic Sans MS if present; otherwise Arial), no
rotation, no ordinary shadow, no outline if selectable, solid blue face and
contrasting orange extrusion if the effect permits it. Keep the same
font/style/word/position. A box about 4 x 2 inches gives room for effects.
If the program offers a mode matching SO COOL, use it; otherwise screenshot
the effect selection and record its name. The numeric mode is not a UI label.
If setting a solid side changes the mode, keep the original mode's gradient.
Use Save As for each branch; do not repeatedly change unrelated settings.
Do not force the same measured bounding box after enabling an effect: whether
Print Shop automatically changes it is part of the experiment.

| stem | derive from | only intended change | question |
|---|---|---|---|
| hg00_base | new | no deformation, extrusion disabled | intrinsic face and bounds |
| hg01_extrude | hg00 | enable extrusion, horizontal left if possible | effect reservation, raw units |
| hg02_depth | hg01 | change only depth/magnitude to clearly different setting | double vs vector magnitude |
| hg03_direction | hg01 | change only direction (vertical or diagonal) | axis sign and angle |
| hg04_resize | hg01 | resize width only, approximately 2x; no effect setting edit | proportional vs absolute depth |
| hg05_taper | hg00 | select SO COOL-like progressive taper, no extrusion | independent envelope |
| hg06_taper_extrude | hg05 | enable same effect settings as hg01 | effect/warp order |
| hg07_outline | hg00 | enable visible black outline, no extrusion | stroke-only geometry |

First four are enough to start. If a depth slider is unavailable, skip
hg02 and capture the available UI. If no isolated extrusion can be created,
copy the SO COOL object to a new blank document and save a copy with the
extrusion disabled; report any other edits. Never overwrite artist originals.

For each specimen save SIG and PNG using identical DPI (300 preferred, 150
acceptable), Actual/Print Size, Save All Objects (not Save Selected Objects).
If convenient put two small identical fixed-position marker shapes far apart
on the page before making hg00, leave them unchanged in every copy. They
provide registration if the legacy export crops around objects. Keep them
well separated from the headline, and retain a screenshot showing the page
and selection bounds. Do not stretch/crop the exported PNGs afterward.
Capture one screenshot of the effect panel per relevant setting, or write
its actual label/value into a text file. Exact settings are more useful than
an assumed slider percentage. If adding markers is troublesome, skip them
and preserve the export size shown by the dialog. A genuine artist export
is still preferred over XP for visual fidelity of the existing art.

Optional, only if energy permits: controlled ordinary text outline widths
with same font and arch; identical headline regular/bold/italic/bold-italic
with no effects; full CONSUME artist export when available. Not necessary
for this first pass.

## Collection on host

Copy the new files out with the VM shut down; keep new fixture batch separate
until inspected. The probe can consume a directory or zip of SIGs:

```
python3 tools/probe_headline_effect_geometry.py /path/to/headline-lab > headline-lab.json
```

The lab needs no native rebuild. Compare original PNGs at their documented
physical density and register only if necessary. Test the competing displacement
models with the controlled depth/size/direction changes before editing
pmwgraphicrenderer.cpp. Keep existing gradient, taper centerline and ordinary
arches untouched unless new evidence contradicts them.
