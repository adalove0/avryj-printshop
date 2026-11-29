# Ordinary text outline scaling — native3 follow-up, 2026-11-29

## Native evidence boundary

User supplied `headline-lab-native(3).zip`, `current(6).png` (cigarettes),
`current(7).png` (CONSUME), both complete artist JPEGs, and the native build
and CTest log. All five CTest suites passed (13.76s), 47/47 lab exports,
scene/warning/font commands succeeded. `render_regression.py` reports same-grid
3.1880544581618655 CONSUME and 8.292810288065844 cigarettes, both original
comparisons preview-only. These are not XP or artist pixel fidelity scores.
Exact local HEAD and dirty status were not included in this archive; base for
this incremental patch is reconstructed source 3b210a8. Native tests are
user-reported; the candidate below has not been native compiled or rendered.

## Headline bold acceptance

Font diagnostics show vectorBoldFallback=1 for hf01 and hf03 and 0 for hg00
and hf02. Blue pixel counts XP / previous native / current native:

- regular: 55315 / 56589 / 56589
- bold: 74403 / 56589 / 73745
- italic: 51033 / 53819 / 53819
- bold italic: 68933 / 53819 / 70649

Both previously identical pairs now differ. Keep the conditional fallback;
its size is a fitted approximation, not a decoded Print Shop metric. Do not
claim exact contours. See `headline-lab-native3-comparison.json` for all 47.

## Relative ordinary outline — stronger scaling evidence

`to02_medium`, `to04_arch` and `tw04_arch_stretch` use 72pt, same outline
mode 0xffffffff, relative=1 and width 786. The last specimen has resource
scaleY 2.4423675537109375, first two 1.0. Its filename says arch but the
stored warp id is zero: it is a fitted, unwarped text control. Use it as such.
All XP and native exports in this isolated lab are 1203x1578, nominal 150dpi.

`tools/probe_text_outline_scale.py` estimates color coverage directly:
for blue/black over white, blue= B-R, black=1-B, total=1-R (normalized RGB).
Threshold total coverage at 0.5, use Euclidean distance transform and a
one-pixel ramp to fit the observed blue area. This is a discrete equivalent
inset, not a contour registration or physical-width measurement. It avoids
losing antialiased pixels in threshold-only counts.

| specimen | XP blue fraction | native blue fraction | XP inset px | native inset px |
|---|---:|---:|---:|---:|
| medium | .6384 | .5947 | 2.50 | 2.90 |
| arch medium | .5382 | .4898 | 2.55 | 2.90 |
| fitted medium | .5510 | .6629 | 6.05 | 4.60 |

XP ratio 6.05/2.50=2.42, near serialized scaleY 2.4424. Candidate relative
inset = raw/65536 * font point size * 25 * 1.4 * scaleY. In XP pixels the
coefficient inferred separately from each plain/stretched control is ~1.39
and ~1.38. 1.4 is rounded. Previous 5/3*sqrt(scaleY) overestimates plain width
and underestimates fitted width. Candidate predicts 2.52 and 6.15 px at
150dpi. The stored width is not asserted to be a physical point value.
Keep the hairline, explicit point width, clipping/stroke operation, arch
geometry, headline effects and other output behavior unchanged. Add
synthetic and real-fixture scaling checks. No new XP specimens needed.

Cigarette upper/lower titles have scaleY 4.34716796875 / 4.132232666015625,
raw relative widths 786 / 491. The proposed width increases by factors
0.84*sqrt(scaleY), ~1.75 / ~1.71 respectively. The full artist JPEG shows
more black in both outlines than current native. Original XP cigarette
preview has a DIFFERENT lower-title shape (not a valid target for the
lower artist title); do not fit to it. Preserve original JPEGs privately.
Full CONSUME JPEG now supplied; prior XP export is still incomplete.

## Acceptance

Run existing five CTest suites, render_headline_lab.py, render_regression.py;
compare all three controls with the probe and inspect both artist title
regions. Target native blue fractions closer to .6384, .5382, .5510,
without changing plain/hairline/explicit-width rendering or glyph silhouettes.
Do not assume new candidate works until the native evidence arrives. Lab
archive now includes Git HEAD/tree/status, selected source hashes and CLI
hash to make future reconciliation less manual. It cannot prove that the
binary was built from the recorded source; use the normal build command.

Next independent research: headline 17/0 edge, 4/1 depth and shadow controls.
