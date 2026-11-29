# Controlled headline lab major checkpoint — 2026-11-29

## Last native evidence and current boundary

`2c15b5c` (or equivalent local rebased tree): user supplied `headline-lab-native(2).zip` and `current(5).png`. All 47 exports, scene and warning commands succeeded; CTest stdout was not supplied. Red-title outlines are visibly restored; ordinary text control counts below. No inference of pixel-exact artwork, complete native tests, or Windows delivery. The new bold fallback commit is **not** user-rendered yet. Actual user HEAD may differ because the user amended and later rebased local fixes; compare trees before integrating. Do not force-push as a routine integration step.

| control | XP blue/black | restored native blue/black |
|---|---:|---:|
| plain | 17312/0 | 16800/0 |
| hairline | 15048/2264 | 13721/2195 |
| medium | 11028/6284 | 9583/6423 |
| explicit 8pt | 0/19052 | 0/17002 |
| medium arch | 5728/4950 | 4611/5006 |

Native regular/bold PNG decoded arrays are identical, as are italic/bold-italic. The XP bold control has 74403 blue pixels vs 55315 regular; italic bold 68933 vs 51033. The known style bits 1/2 are correct; the cause may be unavailable distinct font faces or vector extraction ignoring synthetic weight, not proven. The new `headlineGlyphPath` compares requested and normal vector paths at identical slant and size, and applies a stroked-path union only when they are equal. Candidate radial expansion 2.2% of pre-fit ink height, then fit to bounds. Distinct installed bold geometry is preserved. This is not a decoded Print Shop font metric. `tools/probe_headline_bold.py` reproduces XP-only mask fits (~0.917 IoU; radii 7 and 5.5 pixels, normalized 0.0241 and 0.0189) using an assumed 1.85 aspect correction. Native paths, layout and fonts can still differ. Add synthetic counter-preservation and no-double-bold tests and real-font requested-path checks. `--fonts` logs `vectorBoldFallback`, and `render_headline_lab.py` collects that command for all 47 fixtures. Verify both bold controls differ from the regular controls and compare blue areas, shape and artist image; do not assume improvement from a larger ink count alone.

## Next work, in order

1. Integrate and compile; run five native suites (save stdout), render lab and artwork, send ZIP and two PNGs. If fallback not activated but raster output remains identical, inspect font reports and normalized paths; avoid arbitrary unconditional emboldening.
2. Headline mode 17/0 edge effect (ho04, CONSUME); deeper depth mode and vertical geometry; preset 59 taper and extrusion appearance, compare artist JPEG. Keep established gradient and arch geometry. Full CONSUME artist export still missing.
3. Implement isolated ordinary graphic shadow and headline shadow controls from VIEW, softness, color and opacity transfer; compare hard/soft and endpoints before claiming fidelity. New gs01 and gs03 VIEW angles are 0.785398 and 1.550391, consistent with radians, as are the original VIEW research floats; degree values in prior chat were conversions. Head gradient angles are radians but sign conventions may differ.
4. Radial gradient type 1; ordinary box-relative warp and font-size/outline semantics (explicit 8 pt fully consumes glyph but black silhouette still differs). Unsupported headline outline modes and presets; narrow warnings by verified effects. Validate SVG/PDF fidelity.
5. Keep existing GUI/print/lenticular functionality; Windows install, pitch physical comparison, color gamut/ICC, PDF/SVG input and multipage work remain open. Do not expand scope until requested.

No further XP fixtures requested. All 47 are paired with full 150dpi exports, including original BMP preserved in private `ada_core.zip`. Original controls share XP's 8.02x10.52 inch 1203x1578 coordinate space; artist JPEG is more reliable for original artwork registration. `tw02` was shrunk vertically only until entire HOOH fit, not to induce squash; identical pixels with wide specimen don't establish general vertical invariance. `hg09` changed gallery to path curves, default straight selected. Ordinary text outlines none/hairline/medium/8pt/medium+arch. See lab docs for exact controls. User prefers minimal compiler instructions and periodic complete archives, not gratuitous GUI mockups. Native Qt dependency unavailable in assistant container; no native validation claims.
