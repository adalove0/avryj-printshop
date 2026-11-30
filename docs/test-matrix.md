# Acceptance tests, fixture requests and evidence protocol

2026-11-28. No tests below are claimed passed unless evidence explicitly says so. Use existing files first. Tests are work items, not instructions to run all during Avery's visit. Capture exact commit, platform, tool/app version, source hash, and output settings. Keep artist-owned evidence private and obtain permission before publishing. Do not include fonts, credentials, or proprietary program binaries.

## Test matrix

| ID | Test | Procedure and pass criterion | State |
|---|---|---|---|
| T00 | Native build | Fedora `cmake --preset debug`, build, `ctest --preset debug`; Windows UCRT64 `bash tools/build-windows.sh`. Record logs and actual tests run/skipped. | New precision commit unverified |
| T01 | Package | Start portable executable from Explorer with no MSYS2 PATH; CLI staged smoke tests; verify no loader errors. | Earlier build required DLL workaround; new collector pending |
| T02 | Updater | Install shortcuts; automatic startup offer on remote difference; Later retains current app, Update now closes app and launches updater; successful restart, no-change update, simulated failure, offline; working package remains available, logs accessible, no visible terminal. Test from actual Surface. | Simulated shell tests reported passed; GUI pending |
| T03 | Revision check | Launch at upstream match; publish controlled commit, check reminder; pull but fail build and verify reminder persists; offline/manual check. Confirm app continues printing. | Local git tests reported passed; GUI pending |
| T04 | Inch target | Ordinary Print built-in stroke-free Letter square; measure both ink edges with suitable instrument, record actual readings/uncertainty. | Qualitative exact pass 2026-11-28; repeat numeric |
| T05 | Precision geometry | Center, top-left, custom offsets; canvas vs paper; overflow rejected. Compare expected mm and generated PDF page/ink geometry, then physical supported media. Test landscape and cancel paths. | C++ tests written; not run in assistant environment |
| T06 | Driver | On MG2522 record each offered media/size pair, driver version, fit/borderless options, default vs selected-job diagnostics. Capture screenshots of disabled Letter/glossy. Use supported combinations for prints. | Open |
| T07 | PNG control | Same original PNG bytes: record dimensions and pHYs, intended print size, compare IrfanView (known-good) with failing viewer/PDF workflow; same printer/settings. Measure both axes/position. Future candidate actual-size raster source only if implemented. | User reports IrfanView success; comparative measurements missing |
| T08 | Registration | Letter crosshairs: horizontal 152.4 mm, vertical 203.2 mm, diagonals and inch square; measure multiple rows/columns. Compact square in supported glossy mode. Repeat to estimate feed variability. | New targets implemented, untested |
| T09 | Visual regression | `python3 tools/render_regression.py` after native build. Review v3 changes, card/donut widths, typography; obtain proper original exports before quantitative scoring against original. | Tooling self-test passed earlier; post-width render pending |
| T10 | Artwork output | Representative SIGs, original paper or explicit precision placement; inspect visually, measure reference distances. Confirm warnings on approximations. | Open |
| T11 | Pitch observation | Same lens and known-good print pipeline; observe current test, closest candidate/no-match, next base, range/increment, visual judgment, optional color vs high-contrast controlled comparison. | Coarse-to-fine and color difficulty observed, no measurements yet |
| T12 | Project inspection | Hash original, identify magic/container, list entries safely, identify settings and assets without executing embedded content. Compare one controlled Save As if useful. | Sample inspected; XML/external paths identified, controlled save and version validation pending |
| T13 | Raster conversion | PNG/JPEG/TIFF fixtures with known pixel dimensions, physical metadata present/absent/conflicting, alpha, ICC, orientation, bit depth and multipage TIFF. Compare supported lossless pixel data; JPEG tolerance; warn/reject unsupported or lossy options. Verify exact requested physical output dimensions. | Planned after SIG/print milestones |
| T14 | Page/vector conversion | Known-size PDF (including multipage, rotations/page boxes) and SVG (units/viewBox, fonts, transparency, raster embeds). Compare geometry, page selection, vector content vs raster fallback, unsupported warnings. | Planned |
| T15 | Legacy/authoring imports | Standalone WMF with known bounds and existing decoder primitives; representative XCF with layers/masks and known composite. Compare with original app reference; do not claim editable round trip. | Planned feasibility |
| T16 | Conversion workflow | Open inspect export print from supported inputs; explicit destination/overwrite choice, no source mutation; test page count, missing size, warnings, export cancellation, unsupported features; test Windows GUI with no terminal. | Planned |
| T17 | Format education/preflight | Loaded type blurb, actual metadata and capabilities; target/settings changes update truthful loss summary. Test SIG→PNG, alpha PNG→JPEG, profile/bit-depth changes, multipage PDF→raster and animated GIF→still; no warnings about features absent in source, no claim of editable round trip. No routine acknowledgement gate; explicit decisions for approximate rendering, overwrite or deliberate clipping. | Planned |
| T18 | ICC management | Inspect tagged sRGB/wide gamut and untagged/invalid profiles. Test preserve, explicit assign vs convert, target embedding/reopen, known reference color patches/tolerances, no silent tag loss, no resampling. Capture print-service spec, driver/app management and physical test separately; do not claim colorimetric equality from RGB values. | Metadata evidence in F14; implementation/physical test pending |
| T19 | Multi-item actual-size sheet | Different-sized items and repeated copies on accepted sheet, landscape, gaps, boundary rejection, deliberate overlap and clipping, one impossible fit, optional permitted 90° rotation. Measure each item and spacing in PDF and physical output; no silent scale/crop or automatic rotation of lens-sensitive content. | Planned |

## Fixtures / evidence requests, stable IDs; prioritize by P-level

| ID | Priority | What to obtain | Why / isolation |
|---|---|---|---|
| F01 | P1 | Existing cigarettes SIGs, v3 PNGs, current post-width PNGs and scene/warnings | Test generalized 25 native units/point Path correction; no new SIG needed initially. |
| F02 | P1 | Full CONSUME original PNG (Save All Objects), full cigarettes original with matching canvas, exact fonts/face and driver/export metadata | XP CONSUME only selected background; cigarettes different canvas. Keep untouched originals; no blind rescale. |
| F03 | P1 | Same ordinary font/size/box, regular, italic, bold, bold-italic, especially actual Hanken Grotesk face; match source/export | Isolate real vs synthetic slant; existing italic fixture first. |
| F04 | P1 | Same red arched text, independently vary glyph width/height or tracking if UI permits, outline width and on/off; pair unwarped baseline | Separate envelope mapping from glyph contours and stroke. |
| F05 | P1 | Same headline text/font/box with style, size, shadow/outline toggles; actual CONSUME face | Decode mode 17/0 vs secondary effect; avoid assuming visually perceived shadow equals encoded effect. |
| F06 | P1 | Same headline with preset 59, plain and altered taper if available; gradient 0/45/90, effect off/shadow/extrusion and signed displacement variations | Isolate SO COOL mapping, bounds, fill coordinate domain and secondary fill. Existing headline fixtures first. |
| F07 | P2 | One actual pitch-test PNG exactly as emitted, corresponding PDF if present, screenshot of IrfanView working print settings and failing app, intended physical dimensions | Compare printing rather than reconstructing image; preserve PNG metadata. |
| F08 | P4 | One pitch session with initial nominal/base, candidate values, increments/range, test type/color, closest candidate (even if none exact), next base and eventual result | Observe iterative refinement and uncertainty; no extra print jobs required if current work already supplies evidence. |
| F09 | P4 | Supplied original `.lentigram` XML and referenced PNGs (see F14); optional controlled Save As/settings screenshot; raw private archive outside Git | Container and external references identified; validate schema/version and semantics only if useful. Grape's role/version and output can be recorded separately. |
| F10 | P1 | Existing stroke controls and, only if needed, same Path width 0/1/2/6/29 at 150/300 DPI | Verify point-width model and caps/joins/scale. |
| F11 | P3 | Small synthetic PNG/JPEG/TIFF controls and representative artist files only as needed; include DPI/ICC/alpha/orientation and single/multipage cases | Raster decode, metadata and conversion loss; start synthetic, avoid collecting private artwork unnecessarily. |
| F12 | P3 | SVG physical-unit and viewBox examples; PDF with two differently sized/rotated pages, embedded fonts and mixed raster/vector artwork | Page geometry, export fidelity and vector preservation. |
| F13 | P3 | Standalone WMF plus matching native render; one layered XCF plus GIMP composite export | Test standalone bounds and visible-composite import before considering editable formats. |
| F14 | P2/P4 | Received `for aba.7z`: nine frames, one GIF, final PNG, PDF and project XML. Inventory in lentigram-evidence.json; retain original private archive. | T07 digital reference: PNG/PDF equal RGB and physical geometry; T12 XML external assets; T17 frame loss; T18 tagged source vs untagged output. Final artwork pair is not known to be pitch-test output. |
| F15 | P2/P3 | Exact print-service profile/spec (name and permitted ICC file), synthetic color patches with known sRGB and wide-gamut profiles, untagged/invalid ICC controls; supported paper/driver settings | Verify conversion vs assignment, embedding, color management and appearance; do not bundle proprietary profiles without permission. |
| F16 | P2 | Representative small artworks/copies Avery would combine, desired gaps/orientation; synthetic physically sized squares/rectangles and oversized control | Actual-size multi-item sheet acceptance without unwanted scaling; use synthetic first. |

## Minimal records to keep

Print record: date, app/version, source SHA-256, source pixel dimensions and embedded DPI/pHYs if raster, intended mm, paper physical size, driver-selected size and media, printer model/driver version, orientation, quality/resolution, scaling/fit/borderless, diagnostic report, measured X/Y mm and uncertainty, offsets, notes. Do not substitute nominal DPI for observed dimensions. User measurements establish physical behavior, not just a successful spool.

Pitch observation record (research notes, **not a new product schema**): session ID; app/version; lens identifier and nominal LPI if known; orientation, image/project reference, paper and print record; test type (color or other); base pitch; candidate values/range/increment as actually exposed; pattern/size and print settings; parent test; outcome `not assessed / no clear match / closest only / accepted`; chosen candidate if any; next base; subjective visibility and notes. Preserve ambiguity rather than filling unknown values. Confirm how she judges alignment and whether every test prints all candidates or one file per candidate. If a color test is difficult, ask what she sees, what she normally does, and whether an existing alternative pattern is available. Do not assert the failure mechanism.

### Next practical sequence

1. Validate latest native builds and delivery as release gates. Preserve working ordinary Print and numeric calibration baseline.
2. **First product milestone:** rerender SIG artwork, verify stroke correction, obtain matching original exports, resolve remaining text and headline fidelity with targeted fixtures. Record regression results.
3. **Second milestone:** validate precision placement, registration, native driver settings and IrfanView PNG control. Capture available pitch evidence if convenient without interrupting the artist. Investigate full-letter glossy limitations; do not assume a bypass.
4. **Third milestone:** shared physical content model and common format read/export in bounded slices; start PNG/JPEG, then TIFF/PDF/SVG, standalone WMF and XCF feasibility. Use T13–T16 and F11–F13. No arbitrary pairwise or editable conversion guarantees.
5. Lentigram sample inspected read-only; pitch workflow and further schema validation remain research, not implementation. DNG and native authoring deferred.

T07 update: exact decoded RGB comparison and near-identical PDF/PNG physical geometry passed for the final lenticular artwork control pair (F14). Physical print comparison, cause of failing application sizing, actual pitch-test pair F07 and ICC appearance remain unverified. This is not a new native application test.

## Major checkpoint native acceptance additions (all pending)

- T20: `artwork-workflow` synthetic C++ suite: anisotropic pHYs, missing density, preserved pixels/alpha, explicit ICC assignment vs conversion, sizing limits/source protection, JPEG flattening, actual-size sheet geometry and PDF print. Run with existing output/corpus tests.
- T21: both design reviews as acceptance script, including folder navigation, unit prefs, zoom, export directory/reset, native print reset, batch queue, drag/snap and fit/fill/clipping. See UX-01–12 in design-review-implementation.md; verify written subset first, open requirements are not implemented.
- T22: packaging smoke with calibration PNG→JPEG outside MSYS2 PATH; optional TIFF plugin; confirm staged replacement and update notification.
- T23: compare original 600 DPI F14 PNG with IrfanView and Avryj Printshop in supported print configurations. Numeric dimensions, DPI and media captured. No claim of Canon Letter glossy bypass.
- F17: actual mechanical and optical pitch-test samples (B&W and color where available) with X/Y DPI and physical dimensions; preserve closest candidate and no-match transitions. No extra artist work unless needed.

Native configure attempt in this checkpoint failed before compilation because Qt6Config.cmake is unavailable; independent binary and shell/Python tests are separate evidence, not T20–23 passes.

### Native batch and print follow-up (2026-11-29)

- T16: warned SIG batch must permit Cancel/Yes before conversion progress exists; Cancel creates no files; Yes converts approved files; preview description remains accessible. Confirm actual native behavior.
- T19: use movable one-inch target for duplicate/placement tests; the Letter calibration canvas deliberately includes whitespace. If printer is silent after submission, compare discovered and registered destinations and investigate the OS queue before retrying. Verify PDF output independently of physical printer availability.

### Latest acceptance overlay — lenticular checkpoint

T16 batch conversion and batch export reported working by Ada at 6c65512. T04/T05 user reported ~254 mm at 100%, within 1 mm (target and axis not specified); record separately from earlier 25.4 mm qualitative test. Not evidence of sub-mm registration or repeatability. T01–T03 actual Windows retest pending.

| ID | Test | State |
|---|---|---|
| T25 | Pitch generation: sample-centered phase, both orientations, independent density, invalid/oversized inputs, actual-size geometry/PDF, adjacent duplicate patterns | Native tests written; compile/run pending; compare PDF physical bounds and actual samples |
| T26 | Pitch UI: preview, invalidate on edit, explicit print, closest/accepted history, refine, restore, save/load/new session | Generate/record/refine/invalidate tests written; manual session & hardware acceptance pending |
| T27 | Lentigram XML read-only: observed sample, external/missing/repeated refs, DTD and malformed input rejection, import settings | Synthetic native tests written; actual sample reviewed via independent extraction; native execution pending |
| T28 | Physical optical/mechanical test comparison on known lens, supported media, both printer axes, exact settings, viewing distance, compare existing workflow | Open, no new project fixture needed; obtain original pitch test at next natural session |

T02 startup offer follow-up: `update-offer` exercises synthetic probe results, acceptance/deferral, launch failure, manual offer and modal-dialog deferral with a fake launcher. Native Qt execution and real Windows PID handoff/restart remain unverified until built and tested. Existing read-only probe and staged packaging simulations remain separate.

T02 Windows acceptance follow-up (2026-11-29): Ada reports the automatic update worked on Avery’s machine, but the update dialog did not take focus and had to be located manually. The exact window (Qt offer or WinForms progress) was not identified. Candidate requests one-shot activation for both and grants the detached updater foreground permission by PID before Qt closes. Windows may refuse or revoke foreground permission. Retest both windows on the Surface; verify progress is immediately apparent, no persistent topmost behavior, and successful reopen. Offscreen tests can verify ownership/modality but not OS foreground focus.

T05/T02 printer reconnect incident (2026-11-29): Ada reports Avery reproduced a crash from Precision print > Printer settings > failed printer connection > cancel native dialog. VPN/Wi-Fi transition preceded first crash; cause not established. Candidate suppresses precision preview driver queries after rejection, retains last known page for preview only, disables submission and printer-dependent controls until settings are confirmed again, validates configuration at final Print, and persists bounded local checkpoints around native dialog execution/destruction and refresh. Synthetic cancellation/reconfirmation and removed PDF destination tests do not reproduce a Windows driver fault. Native acceptance: reproduce once on Surface without changing VPN if possible; cancel returns to editable placement, no job submitted, reconnect/confirm and print valid job; if crash, reopen Help > Print troubleshooting log and copy last attempt; if needed collect Windows Application Error faulting module and exception code. No hardware/network causality or crash fix claimed until tested.
