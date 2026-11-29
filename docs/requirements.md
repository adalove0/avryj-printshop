# Project requirements and prioritized backlog

Updated 2026-11-28, after the first successful physical print, live lenticular interview, and user clarification of v1 product priorities. This is the current scope authority; `fidelity-backlog.md` retains the detailed PMW evidence. Status labels: **observed** (reported or measured), **implemented / unverified** (code exists but acceptance outstanding), **open**, **deferred**. Priority P0 = protect working delivery and physical dimensions; P1 = SIG fidelity; P2 = precision printing; P3 = unified conversion; P4 = bounded discovery / deferred work. Within P0, validate changes as a release gate, not a competing product feature. Priorities are proposed sequencing, not deadlines or commitments.

## Purpose and boundaries

**V1 product direction:** a file manipulation toolchain for artists, not an authoring suite. User explicitly orders feature work: (1) faithful SIG ingestion/rendering, (2) a substantially better printing workflow, (3) a unified import/export interface for commonly used formats. See [format roadmap](format-roadmap.md) for the directional capability matrix, proposed architecture, and conversion-specific acceptance gates. The user subsequently authorized an experimental implementation pass after both design reviews; see [design review implementation](design-review-implementation.md) for latest written vs open status.

- Recover legacy Print Shop 21 `.sig` artwork into an independent, read-only decoder, renderer, exporter and actual-size printing tool. Preserve composition, geometry and original files. Deprivatizing the format is worthwhile in its own right, even if Avery does not produce much new work with it.
- Avery uses **Lentigram and Grape** for lenticular production, independently of Print Shop 21. The latest user report names `.lentigram`; earlier messages used `.lenticular`. Verify actual extension/container from the supplied file; do not conflate the names or assume they denote identical formats. The supplied `.lentigram` sample is XML with settings and external relative image references, not embedded image bytes; see [evidence](lentigram-evidence.md). Earlier report of embedded images is superseded for this sample. Current application is not a replacement for either authoring tool.
- Avery identifies printer-driver behavior as immediately useful; the user prioritizes SIG fidelity first, then printing. Maintain the ordinary Print path that produced the successful calibration result. The new precision-print path and diagnostics are separate, awaiting acceptance.
- Avery should never need a terminal during ordinary use or updates. Do not force updates, require internet to print, or sacrifice a known-working installation to a failed build.
- Retain reproducible creative states without requiring redundant PNG/PDF exports. Direct pitch-test printing may be useful; native lenticular authoring/interlacing, full format editing, printer calibration profiles are deferred; common-format conversion is planned after the first two product milestones. The major design-review checkpoint supersedes the earlier requirements-only freeze.

## Interview evidence (user relaying Avery, 2026-11-28)

| ID | Observation | Implication / uncertainty |
|---|---|---|
| OBS-01 | Built-in stroke-free inch square printed exactly on Avery's Windows Surface. | Qualitative pass; numeric measurements, driver and media settings absent. Does not validate full sheet, photo mode or lenticular pitch. |
| OBS-02 | Canon PIXMA MG2522; 8.5 × 11 glossy photo paper, lens attached afterward. Selecting glossy limits paper sizes; choosing an accepted size as workaround forces scaling/limits size. | Separate application geometry from driver capability. Canon documents restricted photo combinations; do not promise unsupported full-letter glossy. |
| OBS-03 | Direct PNG printing in some applications produces wrong dimensions; PNG-to-PDF was a workaround. IrfanView prints the PNG correctly. | Known-good comparison path. Preserve the *same bytes*, intended physical size, driver settings and measurements. Cause of mismatch unknown; distinguish metadata, print dialog and driver. |
| OBS-04 | Avery wants to preserve intermediate steps but finds dozens of PNGs plus corresponding PDFs per lenticular “yucky”. “just the settings i think”; Lentigram project saves settings and references component files in supplied sample. | Preserve settings/source identity and reproduce tests without requiring export files. Exact retention and existing project capabilities to confirm; no assumption that old outputs can always be reconstructed bit-for-bit. |
| OBS-05 | Pitch testing often requires a couple dozen prints/files. If no candidate is aligned, Avery picks the closest candidate and uses it as the base for subsequent steps. | Iterative refinement, not a one-shot selection. Represent no exact match, closest candidate, new base and parent test. Do not label approximate candidate as confirmed pitch. |
| OBS-06 | Avery is currently performing a color pitch test and says alignment is hard to judge with colors. | Record evaluation difficulty/uncertainty. Compare high-contrast test patterns only as an experiment, not a replacement for her color workflow. Ask whether ambiguity is optical, contrast, angle or something else. |
| OBS-07 | Direct pitch-sheet printing without save/convert would be “super useful”; .lenticular export currently not terribly inconvenient. | Bounded high-utility discovery; reading/exporting the project format is lower priority unless it is needed for direct printing. |
| OBS-08 | Avery commonly uses PNG, JPEG, TIFF, PDF, XCF (GIMP), SVG (learning), WMF, SIG, DNG and now Lentigram projects. She considers DNG beyond scope and Lentigram less important if reverse engineering is required. | Prioritize common raster/vector/page conversions; directionality and fidelity must be explicit. Exact extensions and representative variants to verify from real files. |
| OBS-09 | User wants a unified file manipulation toolchain: SIG fidelity first, improved printing second, export between formats third. | Read/render/export capabilities differ; no assumption of arbitrary editable round-trips or new authoring. |
| OBS-10 | User wants a short explanation of the loaded file type and a source-to-target explanation of losses before export. | Contextual education and truthful conversion preflight; use actual loaded features and chosen export settings, not generic scary warnings. |
| OBS-11 | One print service recommended “Photoshop colorspaces”; Avery usually uses sRGB. | Exact requested ICC profile and delivery spec unknown. Preserve embedded profiles; offer explicit conversion and embed profile when supported; do not guess CMYK or Adobe RGB. |
| OBS-12 | Avery wonders whether multiple items can be printed on one sheet if useful. | Explore multi-item actual-size sheet layout, not fit-to-page or automatic shrink. Manual placement/copies first; confirm typical use and media limits. |
| OBS-13 | Supplied Lentigram sample is XML with external references; final PNG and single-image PDF have equal decoded RGB and physical extent. | Read-only discovery substantially complete for one sample. Use pair for digital geometry and future physical control; see lentigram-evidence.md. |


## Prioritized tasks and acceptance gates

| ID | Priority | Status | Task / acceptance evidence | Dependencies |
|---|---|---|---|---|
| WIN-01 | P0 | implemented / unverified | Standalone Windows launch: no missing GCC/GLib/libgsf DLLs, outside MSYS2 PATH; validate new package and logs. | T01 |
| WIN-02 | P0 | implemented / unverified | Install graphical shortcuts, launch, pull/build/test with no terminal, keep working app on failure; close app before replacement. | T01,T02 |
| WIN-03 | P0 | implemented / unverified | Startup and Help update check: compare installed revision, notify only as appropriate; offline and failed-build behavior; no forced update. | T02,T03 |
| CORE-01 | P0 | open | Compile/test current tree on Fedora and Windows; actual results recorded, not inferred from checker. | T00 |
| PRINT-01 | P0 | observed partial | Preserve original exact-size print, repeat measured baseline; both axes, actual settings. | T04 |
| SIG-01 | P1 | open | Rerender after corrected Path widths; validate brown card and both donut contours, preserve composition. | T09,F01 |
| SIG-02 | P1 | open | Match reference exports (full CONSUME, consistent fonts and extents); retain v3 as change detector, not golden truth. | F02,T09 |
| SIG-03 | P1 | open | Ordinary text slant; narrow red arched glyphs and correct outline while preserving exact red and accepted arches. | F03,F04 |
| SIG-04 | P1 | open | Headline CONSUME height/shear/softness/shadow; SO COOL taper/bounds/rotation, gradient coordinates and extrusion. | F05,F06; existing raw records |
| SIG-05 | P1 | open | End-to-end export and real artwork print on intended paper; check dimensions and visual fidelity, maintain approximation warnings. | PRINT-01,T09,T10 |
| PRINT-02 | P2 | implemented / unverified | Precision placement/preview: canvas vs paper, center/top-left/custom offset; no silent scale/crop, reject overflow; test native PDF and printer. | CORE-01,T05 |
| PRINT-03 | P2 | implemented / unverified | Driver diagnostics copy report for selected job; record native media settings, margins, resolution and driver version separately. | T06 |
| PRINT-04 | P2 | open | Determine which supported paper/media combinations give adequate quality; full-letter glossy unresolved. Verify restrictions with driver, no undocumented bypass or false paper declarations. | PRINT-03,T06 |
| PRINT-05 | P2 | open | Compare same pitch PNG through failing app, IrfanView, and eventually our actual-size output; isolate scaling/metadata/placement. | T07,F07 |
| PRINT-06 | P2 | implemented / unverified | Full-sheet registration and compact one-inch targets: measure center-to-center and both axes on supported media, establish repeatability. | T04,T08 |
| PRINT-07 | P2 | implemented / unverified (partial) | Multiple artworks/copies per sheet, explicit per-item physical size and placement, gaps/margins, optional 90-degree rotation only when permitted, preview; allow overlap; reject overflow unless explicitly permitted; no implicit rescale. | PRINT-02,FMT-01,T19,F16 |
| PRINT-08 | P2 | planned discovery | Establish exact print service profile requirement, identify current driver vs application color management, avoid double conversion; physical color test only with specified media and profile. | COLOR-01,T18,F15 |
| FMT-01 | P3 | implemented / unverified (transitional) | Shared physically dimensioned content interface; route SIG through adapter without altering accepted geometry; preserve per-page units and source metadata. | SIG-01–05, PRINT-02; format-roadmap.md |
| FMT-02 | P3 | implemented / unverified (subset) | Open and export PNG/JPEG/TIFF supported raster subset, with explicit size, DPI, alpha, bit depth/color and metadata policy. | FMT-01,T13,F11 |
| FMT-03 | P3 | planned | Import/render PDF and SVG with explicit pages, physical sizes and vector-preservation/fallback semantics; reuse existing output encoders. | FMT-01,T14,F12 |
| FMT-04 | P3 | planned | Standalone WMF import via existing decoder where supported; composite XCF reading feasibility; WMF output and editable XCF deferred unless justified. | FMT-01,T15,F13 |
| FMT-05 | P3 | implemented / unverified (partial) | Single open/inspect/print/export UI with available formats, conversion warnings, destination collision checks and explicit page/size choices. | FMT-02–04,T16 |
| FMT-06 | P3 | implemented / unverified (partial) | Short educational format blurb on loaded file; actual metadata, page/frame count, limitations and optional expanded details, separate from generic format capability. | FMT-01,T17 |
| FMT-07 | P3 | implemented / unverified (partial) | Source-to-target preflight based on document features and selected encoder/options: preserve, flatten, rasterize, discard, convert or unknown; explicit confirmation for material loss, no fabricated claims. | FMT-05,T17 |
| COLOR-01 | P3 | implemented / unverified (named raster RGB only) | Inspect/retain ICC metadata, explicitly handle missing/invalid profile; distinguish assignment vs conversion, embed valid target ICC where supported; sRGB and requested profile first, no blind CMYK/wide-gamut promise. | FMT-01,T18,F15 |
| FMT-08 | P3 | discovery | Animated GIF observed in supplied project materials; investigate still-frame preview/export only if useful, warn about discarded animation. No animation encoder/editor commitment. | T17,F14 |
| PITCH-01 | P4 | discovery | Observe one representative session, capture parameters, candidate selection and no-match transition; determine minimum direct-print utility. | F07,F08 |
| PITCH-02 | P4 | discovery | Preserve source/settings and parent test, distinguish closest from confirmed; assess whether existing Lentigram project saves enough to avoid any new format. | F08,F09 |
| PITCH-03 | P4 | deferred implementation | Consider direct print of existing pitch PNG or generated test without persistent export; decide only after PITCH-01 and PRINT-05. Explicitly optional export. | F07,F08,PRINT-05 |
| PITCH-04 | P4 | discovery | Compare color and high-contrast targets with same pitch, geometry and lens; ask Avery which evaluation works, record ambiguity. | T11 |
| LENT-01 | P4 | observed partial | XML/settings/external-reference inspection completed for one sample; confirm version, schema, missing simulation path and potential utility before implementing. | F09,T12,lentigram-evidence.md |
| LENT-02 | P4 | deferred | Native interlacing/authoring, full editor, replacement of Lentigram/Grape, new project format or comprehensive printer/lens profile system. | Explicit user decision and requirements |

## Architectural constraints

Today `Output` still accepts `PmwScene`; the new Artwork adapter preserves source raster separately and wraps a scene for preview/printing; a truly generic page model is still a proposal. When planning common-format input or a later raster/pitch source, keep it independent of PMW parsing and reuse physical print placement without fabricating a SIG. Resolve image physical dimensions explicitly (user/project metadata, validated PNG pHYs/DPI); pixel count alone is insufficient. Keep source files immutable, never silently stretch, surface approximation and driver limitations, preserve the known-working ordinary Print path. Do not add a novel session format if existing Lentigram settings are sufficient. Use existing fixtures before asking for new ones; avoid artwork-specific heuristics. See detailed fidelity IDs CON-01–05 and CIG-01–08 in `fidelity-backlog.md`.

See `test-matrix.md` for test and fixture IDs, evidence to collect, and decision gates; `assistant-handoff.md` for continuation procedure.

### Additional UX constraints

Format help must distinguish what the format generally supports from what this file actually contains and what our current implementation preserves. Conversion preflight is specific to source features and target encoder/settings; uncertainty must be stated. Color requirements and multi-item placement are detailed in format-roadmap.md. Preserve ordering P1 SIG → P2 print → P3 conversion; minimal shared raster/geometry adapter may be prerequisite to printing without making the full conversion suite a prerequisite. Multi-item printing is optional and must not imply full-letter glossy support. See design-review-implementation.md for current partial implementation.

## Design review follow-up

Both rounds are archived verbatim under `design-reviews/`. [Implementation status and UX-01–12](design-review-implementation.md) supersede earlier UI assumptions: optional cm (in/mm default), no routine loss-ack checkbox, overlaps permitted, explicit clipping/fit, reset and copy-fill, queue and diagnostics improvements, editable printer profiles and multipage composition remain planned. Priorities unchanged.

## 2026-11-29 bounded lenticular implementation (latest status overlay)

Ada reports batch conversion/export works and 100% print approx 254 mm within 1 mm; target/axis/settings not specified. PRINT-01/02 and FMT-05 have additional manual evidence, not complete acceptance; Windows pending. SIG-01 outlines and gradient angle/extent validated in artist comparison; see fidelity research. New authorization: PITCH-03 and LENT-01 move from deferred/discovery to experimental implementation written. PITCH-02 history and settings restoration implemented; PITCH-01/04 physical comparison remains open. PITCH-03 direct in-memory optical and experimental mechanical printing, independent X/Y sampling DPI, physical dimensions, B&W/color, preview and no automatic scaling. Preserve closest/accepted distinctions. LENT-01 read-only sample schema inspection/import; no interlacing. LENT-02 remains deferred. See `lenticular-checkpoint.md` for details, limitations and acceptance. No change to core priorities outside this bounded feature.
