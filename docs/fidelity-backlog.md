# Fidelity backlog — 2026-11-28

Baseline: user repository `b6116c89618468a15e81f858c1a9128848daf655` (Better arches),
user's v3 renders, original Print Shop exports and human inspection. The
human comparison was against Avery's original artwork; the XP exports are
useful additional evidence but are **not** exact reference images yet.
No issue is considered resolved by a code change alone; rerender/inspect.

For current priorities, separate lenticular workflow requirements, and acceptance
tests, see [requirements.md](requirements.md) and [test-matrix.md](test-matrix.md).
Those documents supersede the project-wide sequencing below, while this file
retains its detailed visual findings.

## Reference capture (backlogged, not a prerequisite for this release)

- CONSUME XP export used Save Selected Objects and contains only its background.
  Requested 150 DPI, actual PNG 1652×1916. Original font appears substituted
  in XP. Repeat with Save All Objects, correct fonts, and a documented region.
- Cigarettes XP export used Save All Objects, requested 150 DPI, PNG 1203×1578.
  Dialog shows 8.02×10.52 in, different from the SIG's saved 7.499×9.999 in
  canvas. Determine whether printer margins, app page recomputation or export
  options account for the change. Do not silently align/stretch for scoring.
- Preserve lossless raw exports, exact source SIGs and font/driver metadata.
  Prefer matching canvas extents to nominal DPI alone. No need to collect new
  references before testing the current software/printing pipeline.
- The v3 renders are 1350×1800 at nominal 180 DPI. Both cigarette variants have
  identical v3 PNGs and diagnostics; preserve their distinct source SIGs.

## Artist JPEG reference and next change (2026-11-28)

Avery's supplied `SAVEARTSPACE - AVERY JOHNSON NUMBER 2.jpg` supersedes the XP
export as the preferred **visual** reference for cigarettes. Its 1536x2048
aspect ratio matches the native 1350x1800 canvas. JPEG compression and absent
absolute density prevent pixel-exact or physical-size acceptance. Preserve the
original privately. Both arches are close against this reference; withdraw the
previous proposal to alter the lower arch based on the XP comparison. The
brown card and donut strokes are visually confirmed. The largest remaining
mismatch is SO COOL. See `headline-gradient-research.md` for measured fill
angle, Qt font diagnostics and the targeted candidate correction.

## Open visual issues

| ID | Area | User observation / evidence | Next step |
|---|---|---|---|
| CON-01 | Background italic | Original is more slanted, less clean; weight, spacing, alignment, clipping match. | Same-font regular/italic/bold-italic controls and original fonts. Explicit formatting chain has no italic entry. Do not deliberately degrade resolution. |
| CON-02 | Headline shape | Original softer, rounder, slightly shorter; C openings reveal different background letters. Position matches. | Establish face/style, actual ink bounds vs object bounds and internal size/effect parameters. |
| CON-03 | Headline slant | Original top of glyph farther right. | Isolate font style fields and synthetic shear. |
| CON-04 | Headline shadow/outline | Original appears to have subtle right-hand shadow, not uniform outline. | Compare mode 17/0, effect 0/0, displacement 500/-500 with matched effect fixtures. Avoid guessing that the displacement enables a shadow. |
| CON-05 | Headline gradient | Colors and stop placement visually match. | Preserve. |
| CIG-01 | Upper/lower red title | Arch geometry, letter spacing and placement accepted; glyphs too broad, outlines too thin. Artist JPEG confirms both arches are close; preserve them. | Investigate character-scale / outline stroke semantics with controlled fonts/warps. |
| CIG-02 | Red title color | Original appears redder, ours more orange. Both v3 and XP PNG upper-title region contain exact #ff0000 pixels; serialized color resolves to #ff0000. | Preserve fill; investigate border-to-fill ratio and antialiasing. |
| CIG-03 | SO COOL taper | Original fits into smoke cloud; ours is too large from start to end. | Resolve preset 59 geometry, internal vs external effect bounds. |
| CIG-04 | SO COOL positioning | Ours angled differently; shadow visually blends with smoke in original. | Validate intrinsic and object transforms, effect bounds. |
| CIG-05 | SO COOL gradient | Original blue SO, blue/magenta C, magenta/orange O's, orange/yellow/lime L. Ours wrong. | Primary six colors and stop positions already decoded. All six midpoint floats are 0.5. Angle sign corrected based on measured artist JPEG; native validation pending. Extent and face bounds remain provisional. |
| CIG-06 | SO COOL extrusion | Original colored outer effect differs; direction and depth not yet understood. | Isolate effect kind 1/mode 5, signed displacement -1413/0, secondary orange-to-white gradient. |
| CIG-07 | Rounded card | Brown border too thin. | This update interprets Path width 6 as 6 pt, RGB #996633; visually confirmed in native evidence; retain existing point-width model. |
| CIG-08 | Donut / ellipse | Thin black outline on inner and outer edges missing at preview scale. | This update interprets Path width 1 as 1 pt; odd-even fill still preserved. Visually confirmed in native evidence. |
| PRINT-01 | Physical output | Passed: user reported exact print on Avery's Surface/printer on 2026-11-28. No numeric axis measurements or printer metadata supplied. | Record printer/driver, settings and dimensions when available; test real artwork and lenticular registration separately. |
| PRINT-02 | Canon MG2522 | Avery uses Letter glossy photo paper, attaches lens afterward. Canon support code 4102 documents glossy size constraints. | Precision print placement and registration targets added; validate on supported photo media. Full-Letter glossy remains unsupported by the documented driver; investigate legitimate alternate driver/media/printer support. |
| WIN-01 | Packaging | Native Windows build and physical printing succeeded; standalone launch reported missing GCC, libgobject and libgsf DLLs. | Validate revised collector, system-only PATH smoke test and desktop updater on Avery's Surface. |

Visually accepted in v3: cigarette skull proportions, clipart colors and
positions, mask geometry and background coverage, lower paragraph typography,
absence of unexpected gaps/clipping, SO COOL black outline. Preserve those.
These are subjective acceptance observations, not pixel-perfect verification.

## Stroke-width evidence

Path PORP stroke fields after fill, little endian: kind u16, width u16,
8-bit RGB. Artwork record 0x43 has kind 6, width 6, RGB 99 66 33; record 0x44
has kind 6, width 1, RGB 00 00 00. In the 150-DPI XP export, horizontal
runs of exact #996633 pixels through the rotated lower card border measured
12 pixels at x=100, 200, 400, 600 and 800 (both top and bottom strokes).
Six typographic points at 150 dpi predicts 12.5 px; six native units would
predict 0.5 px. This strongly favors point widths; cap/join/transform and
exact region mapping still require validation. The stroke is centered on the
path by Qt, including both donut contours. Zero retains cosmetic hairline.

The original `1x1_filled_rect.sig` has width 1 stroke around a one-inch path;
its outside ink dimensions may exceed one inch. The new synthetic calibration
sheet intentionally has no outline, no fonts, no format dependencies and no
fidelity warnings. It does not test SIG decoding, only output geometry.

## Next release gates

1. Verify standalone launch and both desktop shortcuts on the existing Windows
   checkout; test a successful pull/build and a failed update without losing
   the working build. Native Windows testing is still outstanding for the new
   updater and packaging changes.
2. Rerender v3 comparisons using the current stroke-width model; confirm the
   donut and rounded card borders visually. Preserve accepted composition.
3. Collect matched reference exports and investigate text slant, character
   widths, headline bounds and WordArt effects using isolated controls.
4. Print representative artwork and measure dimensions/registration at the
   intended paper size. The one-inch square is an initial success, not evidence
   of whole-sheet or lenticular pitch accuracy.

## Targeted experiments when useful (not a task queue for today)

1. Full originals with matching fonts/region; correct the selected-only export.
2. One unchanged font at regular, italic and bold-italic; record exact face.
3. Same Path with width 0, 1, 2, 6 and 29; export at 150/300 dpi.
4. Same headline with preset 59, differing taper; isolate angle 0/45/90 and
   gradient extent; same text with effect disabled, shadow only and extrusion.
5. Same warped text with stroke changed and unchanged width/height; isolate
   glyph width fitting vs character tracking and stroke scaling.

Existing docs/formats/pmw-format.md is the empirical format specification.
Research conclusions here supersede earlier provisional assumptions only where
explicitly identified. Current C++ sources are authoritative for implementation.

## Follow-up raw VIEW evidence

See [graphic-view-research.md](graphic-view-research.md). Two existing shadow controls agree on VIEW+0xb0 and scene bit 16 at +0x60; 46/46 referenced Path/Headline records show consistent flag agreement and 1.25× VIEW dimensions. CONSUME and both SO COOL records have the shadow flag off. No effect rendering was changed; do not equate the separate Head extrusion or candidate stroke modes with the shared shadow.

## Native evidence follow-up

See [native-fidelity-evidence.md](native-fidelity-evidence.md). CONSUME is pixel-identical to v3; cigarettes differs by 2.0009%, visually in the corrected strokes. CIG-07/08 are visually confirmed in the new render (exact join/cap still provisional). Diagnostic registration establishes that most composition landmarks correspond under independent-axis scaling; it does not validate physical dimensions. The lower title warp/placement is visibly still wrong, not just its outline. The new `--fonts` diagnostic needs native validation before further font/warp changes.

## Artist reference, gradient and taper follow-up

The artist JPEG supersedes XP for intended visual fidelity. Both ordinary
arches are close; do not treat the earlier XP lower-arch discrepancy as a
renderer defect. See `headline-gradient-research.md` and
`headline-centered-taper.md`: native gradient direction validated (+27.47°).
Preset 59 now uses a provisional centered taper, based on the unrotated
artist reference. Verify native rendering; exact height ramp, gradient
extent, face weight, outline and extrusion remain unresolved.

Centered taper visually validated for SO COOL; see `headline-span-research.md`.
Candidate stored primary gradient extent now decoded, with defensive fallback.
Native render validation pending for both SO COOL and CONSUME; do not infer
that the effect bounds or remaining glyph weights have been solved.

### Next controlled headline batch

See [headline-effect-geometry.md](headline-effect-geometry.md) for the latest
raw duplicated displacement/double observations and the targeted XP specimen
matrix. No new rendering assumptions introduced; prioritize the first four
controls and paired original exports.

### 2026-11-29 controlled XP lab

47 new matched controls preserved; see `headline-lab-results.md`. First implementation reserves mode 1/5 depth bounds, uses candidate absolute displacement, requests Bold, adds centered presets 32/33 and straight unwarped fitting, accepts new Arch Up record. Native acceptance pending. Next priorities: compare all native lab renders, calibrate depth vertical/magnitude, outline mode 2/3 and 17/0, ordinary 8pt versus preset-relative stroke, object-level shadows, radial gradient. No further XP collection required for now.

### Native lab follow-up (2026-11-29)

See `headline-lab-native-review.md` for measured native baseline evidence and the next outline patch. All 47 native exports succeeded. Headline kind 2/1 and 2/3 exterior-inset model and uniform ordinary text interior-outline model implemented, pending native comparison; bold remains ineffective in the supplied native headline controls despite the correct semantic font request. Do not mark either outline model or font synthesis as visually verified yet.

## Native outline follow-up

See `headline-lab-outline-followup.md`: all 47 native outputs succeeded; kind 2/3 headline area closely matches XP. Ordinary outline widths were accidentally reset by the later mode entry; fix preserves independent fields and adds real-fixture decoding/render assertions. Bold remains ineffective. Native confirmation pending.

### Latest controlled lab checkpoint

Ordinary text outlines restored in supplied native render; compare `headline-lab-outline-restored.json` and `headline-bold-checkpoint.md`. Exterior headline 2/3 coverage remains close. Native bold still identical to regular; candidate conditional vector fallback written, not compiled or rendered by assistant. Prioritize validation, then 17/0 edge, depth, preset 59 and shadows. Preserve earlier empirical gradient and arch results. All 47 lab references available; no more XP required for next sprint.
