# Lentigram sample and output evidence (read-only)

2026-11-28. User-supplied `for aba.7z`, inspected locally. See `lentigram-evidence.json` for original per-file SHA-256, archive hash and metadata. Raw artwork is deliberately not committed; keep original archive private. The checkpoint includes the original compressed archive as a separate private evidence item, not an extracted 471 MB directory. Do not execute embedded content or follow arbitrary file references. This is evidence, not a new implementation milestone.

## Inventory and resource implications

13 regular files: nine numbered PNG source frames (each 50,326,089 bytes, 4724 × 3545, RGB, nominal 600 DPI, embedded 672-byte GIMP built-in sRGB profile); final `FORU.png` (4961 × 4252, RGB, nominal 600 DPI, 8,444,380 bytes); `TETRISGIF.gif` (2904 × 2179, palette, 16 frames, looping, first frame duration 250 ms and transparent index 255); `THIS ONE.PDF` (one page, 890,033 bytes); `Tetris Lentigram Project full.lentigram` (3,685 bytes). The 8.1 MiB 7z expands to 470,675,832 bytes (~449 MiB); do not copy full decompressed data into Git or eagerly decode all frames. Use bounded reads, limits on compressed/decompressed size, lazy page/frame decode and thumbnails; validate representative synthetic large-file cases. The GIF is newly observed evidence, not a demand for animation export. Test source preservation and explicit frame selection if GIF input is later supported.

## Project structure and corrections

The actual extension is `.lentigram`, contents plain XML with `<project>` root. Earlier `.lenticular` name is not verified. This sample stores settings and **external relative file references**, not embedded image bytes. It has 15 print image references (including repeats), four enabled entries referring to numbered frames 3, 4, 6, 8. Nine distinct source PNGs are supplied; all print references resolve relative to project directory. Simulation input refers to `TO PRINT/FORU.png`, which does not resolve as written in this archive (the supplied `FORU.png` is at archive root alongside the project). Do not silently repair project or resolve outside project root; report missing references and allow explicit user relinking in a future read-only tool. One sample does not establish all Lentigram schemas or semantics. XML parsing should disable external entities, DTD, network access; preserve ordered/repeated references, enabled flags, unknown fields and empty vs absent elements.

| Field | Value observed |
|---|---|
| opticalPitchTest.type | COLOR |
| opticalPitchTest.startPitch / endPitch | 50.317 / 50.318 |
| mechanicalPitchTest.startPitch / endPitch | 50.253 / 50.4 |
| test resolution X/Y | 600 / 600 |
| test width / height | 7.086614173 / 4.724409449 (consistent with 180 × 120 mm in inches) |
| print opticalPitch / mechanicalPitch | 50.318 / 50.367 |
| print resolution X/Y | 600 / 600 |
| print width / height | 7.086614173 / 4.724409449 |
| print lensOrientation | VERTICAL |
| print marginsPosition | OUTSIDE |
| print marginWidth / marginHeight | 0.5905511811 / 1.181102362 (consistent with 15 / 30 mm) |
| print rows / cols | 1 / 1 |
| print autoBlendEnabled / transitionCurveWeight / transitionCurveType / sideImagesToBlend | true / 1 / SMOOTH / 0 |

Other sections: quilt, stereoBase, depthOfField, simulation (screenshot/video), bokeh. The print fields are saved values, not evidence of accepted pitch or the exact sequence of physical tests. The print size plus twice the outside margins predicts 210 × 180 mm; the PNG/PDF dimensions corroborate this interpretation. The numbered source PNGs imply ~200 × 150 mm at 600 DPI, not the final art dimensions. Do not derive final geometry from source image size alone. A later controlled save changing one field can verify semantics if needed. No interlacing algorithm inferred. A sample pitch-test PNG and corresponding physical observations are still needed; the supplied pair is an interlaced artwork output, not demonstrated to be a pitch test.

## PNG and PDF control pair (directly verified)

`FORU.png` has IHDR, pHYs, IDAT and IEND chunks only; density 23622 pixels/metre (~599.9988 DPI) on both axes. No embedded ICC, sRGB or gamma chunk; do not infer sRGB from RGB encoding. At stored density: 210.0160867 × 180.0016933 mm. `THIS ONE.PDF` PDF 1.7, produced by cairo 1.18.4; page rectangle 595.321167 × 510.241028 pt = 210.0160784 × 180.0016959 mm. One image covering the full page, 4961 × 4252, 8 bits/component DeviceRGB. Extracted with PyMuPDF, both images converted to RGB, Pillow ImageChops.difference(...).getbbox() returned None (exact decoded RGB equality across all pixels). Rendered a low-resolution PDF preview and inspected it. This validates digital image/page geometry and unchanged RGB values, not the physical print or ICC appearance. PDF does not restore missing source ICC metadata merely by wrapping the raster; no claim about all PDF metadata or printer rendering. Source frames embed GIMP sRGB, final PNG is untagged; cause and intended final color space unverified. This provides an excellent T07 actual-size reference pair separate from the pending pitch-test pair. Compare same bytes through IrfanView and problematic app with settings/measurements captured.

## Scope and follow-up

- Read-only project inspection is now feasible without binary reverse engineering; leave full rendering/export of interlaced projects and authoring deferred. Verify version/schema and how paths behave on Windows before implementation. Confirm whether user wants a project info view, or simply printing the exported PNG.
- Obtain one original pitch-test image, a corresponding PDF if it exists, physical print measurements, and print settings from IrfanView and the failing application. Preserve optical and mechanical pitch distinctions; do not assume the final saved pitch was measured/accepted in this session.
- Use the new control pair for raster/PDF printing and future import/export tests. For conversion of animated images, explicitly distinguish frame vs animation; avoid resampling interlaced outputs automatically. Do not promise lossless physical color from RGB pixel equality.
