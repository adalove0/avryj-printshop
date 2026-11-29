# Native fidelity evidence — 2026-11-28

User-supplied `avryj-fidelity-evidence.zip`, checkout `149e8fc780985a5d737faeb5e54c36338b48579e`; CLI SHA-256 `2e357f8e0465b0adaaf86231befc193e54d8c60b4807b8e976185f0a8aef240c`. The user's earlier native compilation and all three CTest suites passed. This evidence includes 13 source fixtures, 52 successful CLI commands, and current 180 DPI exports. Source hashes were checked against the local fixture corpus. It does not establish GUI or printer acceptance.

## Regression results

- CONSUME vs frozen v3: 0/2,430,000 changed pixels, exactly identical decoded RGB.
- Cigarettes vs v3: 48,622/2,430,000 changed pixels (2.0009%); mean absolute RGB error 1.6499/255. The changed regions visually correspond to the outline correction. The donut now has a thin outline on both contours and the card has the brown border.
- CIG-07/08: visual implementation confirmation; exact original stroke join/cap still provisional. The candidate's brown vertical runs at matched relative horizontal positions are about 14–15 solid pixels at nominal 180 DPI, versus 12 in the original at requested 150 DPI. This is consistent with the six-point model, not six native units. On the native rectangle controls the nonwhite ink bounds of green/shadow are 448x448 px, hairline 449x449, raw width 29 521x521: expansion 73 px, matching 29 points at 180 DPI (72.5 px) within raster rounding. This verifies implementation behavior rather than independently proving the source's width units for all presets.

## Registered diagnostic, not a fidelity score

The original cigarettes PNG is 1203x1578, the candidate 1350x1800. A SIFT feature registration with full affine RANSAC at 3 px threshold produces 1029 ratio-filtered matches, 614 inliers, median residual 0.91 px and p90 2.01 px. Candidate-to-reference mapping:

```
x' = 0.8912251763*x - 0.0002979679*y + 0.1908263504
y' = -0.0005527299*x + 0.8767724349*y + 0.4930823779
```

Dimension ratios alone are 0.891111 and 0.876667. The very small off-diagonal and translation terms support a mostly independent-axis resize of the composition between these two exports. This does not establish the cause (paper configuration, export mapping, etc.) or correct physical dimensions. Do not promote this to an acceptance reference. Optional `tools/register_preview.py` (opencv-python-headless, NumPy and Pillow) saves a transformed candidate, coverage mask, side-by-side and registration report, explicitly without a fidelity score. Existing `render_regression.py` stays unchanged. Synthetic affine and blank-image tests pass.

Aligned inspection: the skull, oval, card and most clipart boundaries register well. Upper title is close but thicker filled contours / thinner relative black borders are still visible. Lower title is more seriously different than the original human assessment indicated: original letters are shorter, the baseline bends more, and final dashes are distributed differently. In the current decoder the text is a single cached line, and the envelope applies to each glyph in object space. Need separate investigation of text scale, baseline, fragment/line mapping and envelope semantics; do not assume changing just outline width will fix it. SO COOL remains too tall, with a different gradient progression. Do not change CONSUME gradient or global stroke units without new evidence.

## Fonts and next evidence

The supplied `fc-match` results are regular-face probes: Times New Roman resolves to Liberation Serif, NewZurica to Noto Sans; Comic Sans MS, BBH Bogle and Hanken Grotesk are present. These are not Qt's actual face selections for weighted/italic requests. The new CLI `--fonts` command uses the same request-building functions as the painter and reports stored name, requested family/weight/italic/pixel size, QFontInfo match and QRawFont primary face. It does not report every per-glyph fallback. No intended font request or rendering change; native rebuild and regression are required. Collector includes the new mode. Current ordinary shadow is unrendered (rectangle shadow control is black, not the same fill as green; no original control PNG to infer the shadow from). Both explicit controls warn about unsupported effects. Do not infer a shadow rendering formula from the current render.

Next minimal task: rebuild, ctest, run `--fonts` on CONSUME and cigarettes. No XP fixtures yet. Later obtain matching font/reference exports, especially complete CONSUME. Keep actual-size print verification separate from registered image diagnostics.

## Superseding reference

The subsequent artist JPEG establishes both arches are close to the intended
artwork. The XP-based lower-arch discrepancy above is not sufficient evidence
for changing the envelope. See `headline-gradient-research.md` for the native
font reports and new quantitative fill-angle evidence.
