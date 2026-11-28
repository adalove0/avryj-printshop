# Acceptance tests, fixture requests and evidence protocol

2026-11-28. No tests below are claimed passed unless evidence explicitly says so. Use existing files first. Tests are work items, not instructions to run all during Avery's visit. Capture exact commit, platform, tool/app version, source hash, and output settings. Keep artist-owned evidence private and obtain permission before publishing. Do not include fonts, credentials, or proprietary program binaries.

## Test matrix

| ID | Test | Procedure and pass criterion | State |
|---|---|---|---|
| T00 | Native build | Fedora `cmake --preset debug`, build, `ctest --preset debug`; Windows UCRT64 `bash tools/build-windows.sh`. Record logs and actual tests run/skipped. | New precision commit unverified |
| T01 | Package | Start portable executable from Explorer with no MSYS2 PATH; CLI staged smoke tests; verify no loader errors. | Earlier build required DLL workaround; new collector pending |
| T02 | Updater | Install shortcuts, success update, no-change update, simulated failure, offline; working package remains available, logs accessible, no visible terminal. Test from actual Surface. | Simulated shell tests reported passed; GUI pending |
| T03 | Revision check | Launch at upstream match; publish controlled commit, check reminder; pull but fail build and verify reminder persists; offline/manual check. Confirm app continues printing. | Local git tests reported passed; GUI pending |
| T04 | Inch target | Ordinary Print built-in stroke-free Letter square; measure both ink edges with suitable instrument, record actual readings/uncertainty. | Qualitative exact pass 2026-11-28; repeat numeric |
| T05 | Precision geometry | Center, top-left, custom offsets; canvas vs paper; overflow rejected. Compare expected mm and generated PDF page/ink geometry, then physical supported media. Test landscape and cancel paths. | C++ tests written; not run in assistant environment |
| T06 | Driver | On MG2522 record each offered media/size pair, driver version, fit/borderless options, default vs selected-job diagnostics. Capture screenshots of disabled Letter/glossy. Use supported combinations for prints. | Open |
| T07 | PNG control | Same original PNG bytes: record dimensions and pHYs, intended print size, compare IrfanView (known-good) with failing viewer/PDF workflow; same printer/settings. Measure both axes/position. Future candidate actual-size raster source only if implemented. | User reports IrfanView success; comparative measurements missing |
| T08 | Registration | Letter crosshairs: horizontal 152.4 mm, vertical 203.2 mm, diagonals and inch square; measure multiple rows/columns. Compact square in supported glossy mode. Repeat to estimate feed variability. | New targets implemented, untested |
| T09 | Visual regression | `python3 tools/render_regression.py` after native build. Review v3 changes, card/donut widths, typography; obtain proper original exports before quantitative scoring against original. | Tooling self-test passed earlier; post-width render pending |
| T10 | Artwork output | Representative SIGs, original paper or explicit precision placement; inspect visually, measure reference distances. Confirm warnings on approximations. | Open |
| T11 | Pitch observation | Same lens and known-good print pipeline; observe current test, closest candidate/no-match, next base, range/increment, visual judgment, optional color vs high-contrast controlled comparison. | Coarse-to-fine and color difficulty observed, no measurements yet |
| T12 | Project inspection | Hash original, identify magic/container, list entries safely, identify settings and assets without executing embedded content. Compare one controlled Save As if useful. | Awaiting file |

## Fixtures / evidence requests, ordered by usefulness

| ID | Priority | What to obtain | Why / isolation |
|---|---|---|---|
| F01 | P1 | Existing cigarettes SIGs, v3 PNGs, current post-width PNGs and scene/warnings | Test generalized 25 native units/point Path correction; no new SIG needed initially. |
| F02 | P1 | Full CONSUME original PNG (Save All Objects), full cigarettes original with matching canvas, exact fonts/face and driver/export metadata | XP CONSUME only selected background; cigarettes different canvas. Keep untouched originals; no blind rescale. |
| F03 | P1 | Same ordinary font/size/box, regular, italic, bold, bold-italic, especially actual Hanken Grotesk face; match source/export | Isolate real vs synthetic slant; existing italic fixture first. |
| F04 | P1 | Same red arched text, independently vary glyph width/height or tracking if UI permits, outline width and on/off; pair unwarped baseline | Separate envelope mapping from glyph contours and stroke. |
| F05 | P1 | Same headline text/font/box with style, size, shadow/outline toggles; actual CONSUME face | Decode mode 17/0 vs secondary effect; avoid assuming visually perceived shadow equals encoded effect. |
| F06 | P1 | Same headline with preset 59, plain and altered taper if available; gradient 0/45/90, effect off/shadow/extrusion and signed displacement variations | Isolate SO COOL mapping, bounds, fill coordinate domain and secondary fill. Existing headline fixtures first. |
| F07 | P1 | One actual pitch-test PNG exactly as emitted, corresponding PDF if present, screenshot of IrfanView working print settings and failing app, intended physical dimensions | Compare printing rather than reconstructing image; preserve PNG metadata. |
| F08 | P2 | One pitch session with initial nominal/base, candidate values, increments/range, test type/color, closest candidate (even if none exact), next base and eventual result | Observe iterative refinement and uncertainty; no extra print jobs required if current work already supplies evidence. |
| F09 | P2 | One original Lentigram project (`.lenticular` reported; verify), optional matching export/settings screenshot; ask permission before storing | Determine actual container, settings and assets, no format assumptions. Grape's role/version and output can be recorded separately. |
| F10 | P2 | Existing stroke controls and, only if needed, same Path width 0/1/2/6/29 at 150/300 DPI | Verify point-width model and caps/joins/scale. |

## Minimal records to keep

Print record: date, app/version, source SHA-256, source pixel dimensions and embedded DPI/pHYs if raster, intended mm, paper physical size, driver-selected size and media, printer model/driver version, orientation, quality/resolution, scaling/fit/borderless, diagnostic report, measured X/Y mm and uncertainty, offsets, notes. Do not substitute nominal DPI for observed dimensions. User measurements establish physical behavior, not just a successful spool.

Pitch observation record (research notes, **not a new product schema**): session ID; app/version; lens identifier and nominal LPI if known; orientation, image/project reference, paper and print record; test type (color or other); base pitch; candidate values/range/increment as actually exposed; pattern/size and print settings; parent test; outcome `not assessed / no clear match / closest only / accepted`; chosen candidate if any; next base; subjective visibility and notes. Preserve ambiguity rather than filling unknown values. Confirm how she judges alignment and whether every test prints all candidates or one file per candidate. If a color test is difficult, ask what she sees, what she normally does, and whether an existing alternative pattern is available. Do not assert the failure mechanism.

### Next practical sequence

1. On Fedora compile/test the latest source; on Surface validate updater and standalone launch before replacing working app.
2. When convenient, capture current pitch test project/PNG and successful IrfanView settings; record observed next-base transition. No new pitch generator yet.
3. Collect native driver reports and actual measurements for supported photo settings and Letter; establish where scaling originates before driver changes.
4. Rerender current artwork; use v3 and existing fixtures first; gather only targeted missing originals/fixtures.
5. Decide if direct actual-size PNG/pitch printing solves Avery's pain before considering Lentigram import or authoring.
