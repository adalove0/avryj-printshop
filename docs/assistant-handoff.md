# Assistant continuation checkpoint — avryj-printshop

**Latest status:** read the final Lenticular checkpoint section and `lenticular-checkpoint.md` first. Earlier dated entries are historical.

Date: 2026-11-28. This supersedes the planning/status portions of the older Printworks handoff. Read `requirements.md`, `test-matrix.md`, `format-roadmap.md`, `fidelity-backlog.md`, `formats/pmw-format.md` and README before making changes. Historical handoff in the continuation archive provides detailed binary research; current code and latest user checkout take precedence over historical descriptions. This major checkpoint includes experimental application code following both design reviews. Native compilation and hardware acceptance remain pending. Read `design-review-implementation.md` first for latest status and review archives.

## Context and working agreement

Ada develops C++20/Qt on Fedora Atomic Sway, toolbox `printdev`, repo `~/dev/avryj-printshop` (formerly `printworks`). GitHub URL user provided: https://github.com/adalove0/avryj-printshop. Avery is the artist/Windows Surface user and practical QA. User prefers lowercase conversational prose, meaningful coordinated patches or Git bundles rather than many snippets, general mechanisms rather than art-specific hacks. Do not distribute artist assets or fonts without permission. User already has work committed; never overwrite their current tree. Ask for actual latest checkout/commit when code work needs it. No assumption latest offered bundle was merged/pushed. Actual latest user-supplied checkout `avryj-printshop.zip` verified at 4e0d6cc7f7f350271a2ae92b372a14457c1f1bab, main. New checkpoint descends directly from it; see manifest. Four untracked lab files in upload were not committed or deleted: three byte-identical to tracked fixtures/references; export.zip remains local. Generated builds and ignored data excluded from clean source snapshot. Live GitHub was not queried for this planning task.

## Revision and validation ledger

| Commit | Purpose | Evidence/status |
|---|---|---|
| b6116c8 | Better arches, v3 user baseline | User built/rendered and supplied inspection and original exports. |
| ff5fa4d | Dedup fixtures, visual tooling, Path widths in points, stroke-free inch calibration, Windows build | 95 distinct binary documents retained; independent checker and Python tests passed; stroke correction awaits visual rerender. |
| cdef39d | Rename to avryj-printshop / avryj_printshop namespace | Windows build and physical print subsequently reported working; runtime DLLs initially missing outside MSYS2. |
| cbbba5d | GUI subsystem, staged portable packaging, graphical update shortcuts | Shell simulation tests reported passed; actual Surface GUI/standalone package pending. |
| 94ea36f | Startup update notice, Help check, built revision vs remote | Local git probe tests reported passed; Qt/Windows GUI pending. |
| d54ec61 | Precision placement, printer diagnostics, compact square and letter registration | Native compile not performed by assistant; precision C++ geometry/PDF tests written; hardware acceptance pending. |
| 09c74d3 | Requirements, matrix, handoff, links | Docs only. |
| d3df9c7 | V1 file toolchain priorities and format roadmap | Verified user checkout; docs only. |
| 4e0d6cc | Artist education, ICC, multi-item print, sample inventory | Docs only; verified latest user checkout. |
| Major checkpoint | Experimental raster adapter, workspace/export/batch/sheet, profile operations, tests | Native C++ blocked at configure; independent tests pass. Both raw design notes preserved. |

One-inch physical print was exact per Ada on Nov 28. No numeric readings or driver settings provided. Do not infer registration, photo mode or whole-page accuracy. Initial Windows DLL failures libgcc_s_seh-1, libgobject, libgsf; launcher with `C:\msys64\ucrt64\bin` on PATH was proposed. User reported successful print, not which fix was used. Revised staged packaging unverified on her machine.

## Current scope (critical correction)

`.sig` is Print Shop 21 artwork; lenticulars are made in Lentigram and Grape, separate apps. Actual `.lentigram` sample is XML with external relative asset paths, not embedded image bytes; earlier `.lenticular` extension unverified. Only settings generally needed to revisit experiments. See lentigram-evidence.md/json. Direct PNG printing via some apps changes dimensions; IrfanView prints correctly. PDF conversion workaround creates redundant files; direct pitch-sheet printing would be useful. Pitch test live observation: if no exact alignment, closest candidate becomes next base; color test hard to judge. Lens applied after printing on Letter glossy. Canon MG2522 driver restricts glossy sizes (documented supported modes in README). Do not treat full-letter glossy as solved by new precision placement. Native lenticular authoring, replacement of existing tools and comprehensive profile subsystem deferred. Both design reviews completed; user authorized bounded implementation. Sample received and inspected; do not re-request it. Private original 7z in continuation archive. Final PNG/PDF exact decoded RGB match and equal physical geometry; no pitch-test output confirmed. 9 large source frames, 16-frame GIF; no full raw data in git.

**Latest product direction supersedes previous ordering:** v1 is an artist file manipulation toolchain. User explicitly prioritizes (1) SIG read fidelity, (2) printing better than current tools, (3) unified conversion. Windows delivery and native tests remain cross-cutting gates. Avery's common formats: PNG/JPEG/TIFF/PDF, XCF (GIMP), SVG (learning), WMF, SIG, DNG and Lentigram. DNG and reverse engineering Lentigram are low priority; User authorized a major implementation pass. Experimental PNG/JPEG/single-TIFF imports and PNG/JPEG/TIFF/PDF/SVG outputs now written; see limits and native gates in design-review-implementation.md. Read `format-roadmap.md` before proposing new dependencies or interfaces. Distinguish read/render/export/editable round-trip; warn before loss, preserve originals and physical units. Do not pretend a raster embedded in SVG becomes editable vector art.

## Reproducibility / commands

Fedora in toolbox: `cmake --preset debug && cmake --build --preset debug && ctest --preset debug`. CLI `./build/debug/avryj-printshop-cli` and GUI `./build/debug/avryj-printshop`. `python3 tools/verify_binary.py tests/fixtures`; `python3 tools/test_compare_render.py`; `python3 tools/render_regression.py` (requires native build; `--baseline-as-candidate` tests tooling only). Art references original PNGs in `tests/reference/original`, current freeze in `tests/reference/baseline-v3`, manifest documents crops/fonts. Original CONSUME XP export only background (selected objects), 1652×1916; cigarettes full but differing printable canvas 1203×1578; v3 both 1350×1800 nominal 180 DPI. Originals preview-only. Source archives contain 95 unique SIGs; older checkpoint contained 96 instances and duplicates. Original archival files remain in old checkpoint. Never claim pixel-perfect fidelity from a v3 match. All future comparison scores must identify region and resampling.

Windows: MSYS2 UCRT64, install packages per README; repo `%USERPROFILE%\dev\avryj-printshop`; `bash tools/build-windows.sh`; staged portable `build/windows-release/portable/avryj-printshop`; graphical desktop shortcuts via `tools/windows-desktop.ps1 -InstallShortcuts`. Existing working app should remain if compile/test fails. No command line for Avery after setup. Check installed `build-revision.txt`, not local HEAD, to detect updates. Read actual scripts before editing.

Original Print Shop XP offline lab VM `printshop-lab`, shut down before `sudo virt-copy-in -d printshop-lab FILE /fixtures` or `sudo virt-copy-out -d printshop-lab /fixtures DEST`; `C:\fixtures` must exist. Capture full original exports and font/driver metadata, avoid selection-only. Original formats and reverse engineering in `formats/pmw-format.md` and historical handoff. Original proprietary software/font binaries not part of this checkpoint. Native Qt/libgsf dependencies were unavailable in earlier assistant container; attempt/verify when needed, never claim native tests merely from structural checks. Preserve user report vs direct tool evidence vs inferred interpretation.

## Next assistant procedure

1. Read the requirements, test matrix, format roadmap and handoff, then exact latest repo if provided. Check branch/commit and reconcile rather than reapplying stale bundles. Lentigram sample already inspected; use evidence document and private archive before requesting more; do not start editor development.
2. Work in priority order: validation as a release gate; then current visual rerender and remaining `.sig` effects; then printer diagnostics/control comparison; then common-format import/export. Gather targeted fixtures only as necessary. Preserve accepted layout, exact colors and ordinary Print geometry. Use existing regression infrastructure.
3. For pitch work, observe one session and determine what the existing project already retains; consider direct print from existing PNG after evidence; generic raster support belongs to the planned toolchain, not a separate lenticular authoring project. Do not invent exact pitch range, lens LPI, colors, software UI or workflow. A nearest candidate is not a confirmed pitch. Record ambiguity.
4. When delivering code, make actual changes against current source and verify integration; separate native compilation, independent checkers, simulated tests and hardware tests. Provide a verified bundle/patch if useful. Update requirements statuses only from evidence.
5. If context is restarted, upload the continuation ZIP and any newer actual repo/project fixture. The archive includes the source snapshot and historical research handoff; no need to rehash previous conversations. Keep prior raw research archive if desired for historical provenance. User authorized substantial implementation after design reviews, but preserve product priorities and avoid scope creep.

## Latest requirements additions

Preserve the three milestone order. P2 multi-item placement/copies on a shared sheet at actual size (no silent scaling or lens-sensitive rotation), P2 print-service color requirement discovery, P3 concise filetype teaching blurb and feature-aware export loss preflight, P3 ICC-aware export and explicit assignment vs conversion. Exact Photoshop-related profile unknown, ask for lab specification rather than assume Adobe RGB/CMYK. GIF observed, animation authoring/export deferred. New tasks PRINT-07/08, FMT-06/07/08, COLOR-01; tests T17–19 and fixtures F14–16. Read format-roadmap.md and lentigram-evidence.md before design. `for aba.7z` expands ~449 MiB, so preserve compressed evidence privately, lazy decode and bounded extraction. New code in major checkpoint; no native validation. Before production push run Fedora build and tests, native UI and regression checks.

## Most recent continuation

Use `design-review-implementation.md` as the latest implementation and design ledger; both review files and HTML prototypes are in the private checkpoint. User asks no further GUI feedback now: proceed with verification and fixes from written evidence. The current development changes are intentionally not pushed to the live repo; integrate on a branch first because the Windows app polls upstream. New `artwork-workflow` test and CLI `--convert`; normal `--export` unchanged. The next assistant must inspect actual latest code, run native tests if dependencies available, and return to P1 SIG fidelity (no new claims about italic/wordart). Keep print geometry separate from driver and color behavior. No evidence that glossy Letter on MG2522 is solved.

## Native validation and research follow-up

Ada reports Fedora build of the major checkpoint e67db47: configuration and 40/40 build steps completed; artwork-workflow (2.42 s), output-geometry (2.55 s), pmw-corpus (0.33 s) all passed, total 5.30 s. This is user-provided native evidence, not independent assistant execution. The first visual regression attempt stopped on missing Pillow. No XP work desired right now. See `graphic-view-research.md` for verified raw corpus relationships and the no-Pillow `tools/collect_fidelity_evidence.py` command. No renderer or C++ changes in the follow-up commit. GUI/hardware/Windows acceptance and visual fidelity remain pending.

## Artist reference and headline gradient follow-up

Native font report supplied by Ada: all six primary requested families match;
CONSUME background ExtraBold upright, cigarette ordinary text Comic Sans
Regular, both headlines request semibold italic but QRawFont style Regular.
Do not equate QFontInfo exactMatch with identical glyph shapes. Artist JPEG
(see headline-gradient-research.md for hash) is preferred over XP for cigarette
visual fidelity. Both arches are close; no lower-arch rewrite. Measured SO COOL
fill ramp angle is +27.80 degrees in screen coordinates vs previous -62.55.
Corrected local headline fill direction to +sin; zero-angle CONSUME unchanged
by construction, native regression still needed. Span/warp/extrusion not
corrected. Keep artist reference and crop private; probe accepts exact crop.
No further XP work requested for now.

## Latest native gradient and preset 59

Ada supplied current.png after 6d4ad2a. Native gradient direction validated
against artist reference; 7,653 changed pixels, confined to SO COOL region.
See headline-centered-taper.md for measurements and isolated centerline
correction. Native build and tests for centered taper pending. Do not change
ordinary arches, rotation, extrusion depth or face weight without evidence.

## Centered taper and serialized fill span

Ada supplied current(1).png after e82cc8a: centered taper substantially
improves left glyph vertical position; diff confined to SO COOL. See
headline-span-research.md and headline-span-inventory.json. New candidate
float immediately after primary angle predicts 524.7 px in artist reference
versus measured 521.5 px; decode and use 1.25 VIEW conversion, fallback for
invalid spans. CONSUME's span also changes slightly; validate both. Face
bounds including extrusion, font weight/stroke, taper magnitude and effect
remain unresolved. Do not claim native build/CTest until Ada reports it.

### After recorded headline span and GUI polish

User provided native `current(2).png` (cigarettes) and `current(3).png`
(CONSUME) following e390f05. See `headline-span-research.md` and
`headline-span-validation.json`: the native gradient extent matches the
serialized model closely (525.18 vs artist 521.50 px), changes isolated to
headline. CONSUME background unchanged; still needs complete artist reference.
Do not infer successful CTest from receipt of the renders. Next native GUI
checkpoint documented in `gui-workflow-polish.md`: profiles, units, direct
batch, sheet scaling/grid and color preview, with fourth offscreen CTest
`desktop-workflow`. No rendering changes. Current native Qt tests not yet run
by assistant; local configure fails at missing Qt6 development installation.

### Preview-first interaction correction

Ada reported that the native app did not resemble the approved previews and
printing opened the OS dialog. Do not equate native controls written with a
usable GUI. The next development commit makes Print preview (Ctrl+P), Export,
and Sheet layout visible from the workspace, opens the application's print and
sheet previews before printer settings, and adds live export and batch source
previews. Native settings are still needed for media and hardware resolution.
The original strict native print command remains available. See
`preview-first-workflows.md` for limitations and native acceptance checks.
Native Qt compilation and actual GUI inspection still pending for this commit.

## 2026-11-29 native UI acceptance feedback

See [native UI fixes](native-ui-fixes.md). Preserve the default 100% physical print behavior and explicit-only print dispatch. The renderer is unchanged in this update.

## Batch and print follow-up

See `batch-preflight-print-report.md`: new native feedback, separate preflight from modal progress, clarify calibration canvases, improve print submission diagnostics. Host CUPS reported no destinations; actual cause of silent printer unresolved. Native acceptance still required; do not claim hardware success from Qt submission alone.

## Lenticular checkpoint (latest)

Actual supplied checkout `avryj-printshop(1).zip` verified at `6c65512`. User reports batch conversion/export working and approx 254 mm at 100%, within 1 mm; do not confuse with the earlier qualitative inch-square test. See `lenticular-checkpoint.md` for exact acceptance limitations, new implementation and next tests. This user explicitly authorized a bounded pitch-testing setup; it does not expand scope to native interlacing or authoring. Tools menu opens preview-first optical/experimental mechanical test, X/Y sampling DPI, direct print, closest/accepted history, JSON settings and read-only Lentigram import. Actual sample recovered from original private archive; do not publish artist data. Current new native tests written, not executed here. The checkpoint contains current source and complete local Git history, private evidence separately, earlier prototypes and binary history. Latest source and actual native test evidence take precedence over older status tables. Do not claim the latest native build or actual printer deployment succeeded until Ada reports it.

## Controlled headline lab (2026-11-29)

Ada provided all 47 controlled SIGs with matched original images; no further XP required. Read `headline-lab-results.md` and `headline-lab-inventory.json`; new fixture/reference directories `headline-lab`. Independent structural checker now passes 142 documents, 7930 records, 1387 arrays after new Arch Up selector and 16-bit straight-end Y correction. First native implementation updates mode 1/5 face allocation and candidate absolute displacement, font Bold, presets 32/33 and unwarped straight path. Native compilation/visual fidelity pending; keep mode 4/1, ordinary shadow rendering, outlines and radial gradient pending. User can run `tools/render_headline_lab.py` to send complete native evidence in one ZIP. No print/GUI changes. Actual supplied source was reconstructed from complete history and incremental 952462e research bundle; verify current branch before merging.

### Latest native lab follow-up

`headline-lab-native-review.md` records the supplied 47 native exports (all successful), XP-only stroke geometry fits, and the new candidate outline implementation. Reproduce with `tools/compare_headline_lab_native.py` against the extracted native archive; the checked-in JSON is pre-patch evidence. User has a local whitespace correction to outputtest.cpp at 95e0133, now included in this patch. Native build and next cigarette/CONSUME renders needed; no new XP files requested. Bold/regular native headline controls are pixel-identical; font synthesis remains open.

## Native outline follow-up

Read `headline-lab-outline-followup.md`. Latest user evidence is `headline-lab-native(1).zip` and `current(4).png`. Includes the local CLI member rename and removes accidental resets of independent text-outline fields. New fixture-level tests are part of pmw-corpus. User may have a separate equivalent CLI fix commit; rebase if necessary. Native verification pending.

## Major checkpoint: restored outlines and candidate bold fallback

Read `headline-bold-checkpoint.md` first for the latest evidence boundary and priorities. `headline-lab-native(2).zip` and `current(5).png` show restored ordinary outlines; 47/47 native exports successful, CTest log not supplied. `headline-lab-outline-restored.json` records measurements. Latest candidate fallback compares actual normal and requested-bold vector paths, applies pre-fit expansion only if identical, and logs the decision through `--fonts`. Native validation pending. All source, private reference archives, screenshots and prior history retained in the major continuation package. Next action is native build, five CTest suites, lab and two artwork renders, then edge/depth/shadow research. No additional XP requests. User's checkout may be rebased; reconcile source trees before integration.

## Native3 validation and relative outline candidate

Read `text-outline-scale-research.md` and measured JSON. User reports all five CTest suites and 47/47 native lab exports pass. Conditional bold fallback activates only bold controls and coverage agrees closely with XP. Both artist JPEGs now supplied; prior original XP cigarette lower title is not the same shape as artist JPEG. New candidate replaces sqrt vertical relative outline scaling with linear scaleY and multiplier 1.4, supported by isolated unstretched/stretched coverage measurements. No new native render for this patch yet; preserve warnings. User HEAD not supplied, patch based on reconstructed 3b210a8; apply check first. Lab script now records provenance automatically. No new XP fixtures needed.

## Native4 relative outline acceptance and preset 59 candidate

See `preset59-envelope-followup.md`. Native4 provenance matches all four
source hashes of reconstructed outline-scale patch. 47 exports succeeded;
new CTest log not supplied. Relative outline scaling measured substantially
closer, especially stretch. Preset 59-only envelope candidate .30.. .95 from
artist silhouette fit; not native-tested. Preserve 32/33 and other effects.
