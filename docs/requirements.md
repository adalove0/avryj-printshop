# Project requirements and prioritized backlog

Updated 2026-11-28, after the first successful physical print and live lenticular requirements interview. This is the current scope authority; `fidelity-backlog.md` retains the detailed PMW evidence. Status labels: **observed** (reported or measured), **implemented / unverified** (code exists but acceptance outstanding), **open**, **deferred**. Priority P0 = protect working delivery and physical dimensions; P1 = next high-value core work; P2 = bounded discovery / later work; P3 = explicitly deferred. Priorities are proposed sequencing, not deadlines or commitments.

## Purpose and boundaries

- Recover legacy Print Shop 21 `.sig` artwork into an independent, read-only decoder, renderer, exporter and actual-size printing tool. Preserve composition, geometry and original files. Deprivatizing the format is worthwhile in its own right, even if Avery does not produce much new work with it.
- Avery uses **Lentigram and Grape** for lenticular production, independently of Print Shop 21. `.lenticular` is the reported project extension; verify the actual extension/container from a supplied file. Do not assume `.lentigram` is the extension. Avery reports Lentigram embeds its constituent images and settings; not yet inspected. Current application is not a replacement for either authoring tool.
- The most immediately useful feature is reliable printer configuration and physically correct output. Maintain the ordinary Print path that produced the successful calibration result. The new precision-print path and diagnostics are separate, awaiting acceptance.
- Avery should never need a terminal during ordinary use or updates. Do not force updates, require internet to print, or sacrifice a known-working installation to a failed build.
- Retain reproducible creative states without requiring redundant PNG/PDF exports. Direct pitch-test printing may be useful; native lenticular authoring/interlacing, full format editing, printer calibration profiles and broad format expansion are deferred. No new implementation authorized by this requirements-only checkpoint.

## Interview evidence (user relaying Avery, 2026-11-28)

| ID | Observation | Implication / uncertainty |
|---|---|---|
| OBS-01 | Built-in stroke-free inch square printed exactly on Avery's Windows Surface. | Qualitative pass; numeric measurements, driver and media settings absent. Does not validate full sheet, photo mode or lenticular pitch. |
| OBS-02 | Canon PIXMA MG2522; 8.5 × 11 glossy photo paper, lens attached afterward. Selecting glossy limits paper sizes; choosing an accepted size as workaround forces scaling/limits size. | Separate application geometry from driver capability. Canon documents restricted photo combinations; do not promise unsupported full-letter glossy. |
| OBS-03 | Direct PNG printing in some applications produces wrong dimensions; PNG-to-PDF was a workaround. IrfanView prints the PNG correctly. | Known-good comparison path. Preserve the *same bytes*, intended physical size, driver settings and measurements. Cause of mismatch unknown; distinguish metadata, print dialog and driver. |
| OBS-04 | Avery wants to preserve intermediate steps but finds dozens of PNGs plus corresponding PDFs per lenticular “yucky”. “just the settings i think”; Lentigram project reportedly saves component files and settings. | Preserve settings/source identity and reproduce tests without requiring export files. Exact retention and existing project capabilities to confirm; no assumption that old outputs can always be reconstructed bit-for-bit. |
| OBS-05 | Pitch testing often requires a couple dozen prints/files. If no candidate is aligned, Avery picks the closest candidate and uses it as the base for subsequent steps. | Iterative refinement, not a one-shot selection. Represent no exact match, closest candidate, new base and parent test. Do not label approximate candidate as confirmed pitch. |
| OBS-06 | Avery is currently performing a color pitch test and says alignment is hard to judge with colors. | Record evaluation difficulty/uncertainty. Compare high-contrast test patterns only as an experiment, not a replacement for her color workflow. Ask whether ambiguity is optical, contrast, angle or something else. |
| OBS-07 | Direct pitch-sheet printing without save/convert would be “super useful”; .lenticular export currently not terribly inconvenient. | Bounded high-utility discovery; reading/exporting the project format is lower priority unless it is needed for direct printing. |

## Prioritized tasks and acceptance gates

| ID | Priority | Status | Task / acceptance evidence | Dependencies |
|---|---|---|---|---|
| WIN-01 | P0 | implemented / unverified | Standalone Windows launch: no missing GCC/GLib/libgsf DLLs, outside MSYS2 PATH; validate new package and logs. | T01 |
| WIN-02 | P0 | implemented / unverified | Install graphical shortcuts, launch, pull/build/test with no terminal, keep working app on failure; close app before replacement. | T01,T02 |
| WIN-03 | P0 | implemented / unverified | Startup and Help update check: compare installed revision, notify only as appropriate; offline and failed-build behavior; no forced update. | T02,T03 |
| CORE-01 | P0 | open | Compile/test current tree on Fedora and Windows; actual results recorded, not inferred from checker. | T00 |
| PRINT-01 | P0 | observed partial | Preserve original exact-size print, repeat measured baseline; both axes, actual settings. | T04 |
| PRINT-02 | P1 | implemented / unverified | Precision placement/preview: canvas vs paper, center/top-left/custom offset; no silent scale/crop, reject overflow; test native PDF and printer. | CORE-01,T05 |
| PRINT-03 | P1 | implemented / unverified | Driver diagnostics copy report for selected job; record native media settings, margins, resolution and driver version separately. | T06 |
| PRINT-04 | P1 | open | Determine which supported paper/media combinations give adequate quality; full-letter glossy unresolved. Verify restrictions with driver, no undocumented bypass or false paper declarations. | PRINT-03,T06 |
| PRINT-05 | P1 | open | Compare same pitch PNG through failing app, IrfanView, and eventually our actual-size output; isolate scaling/metadata/placement. | T07,F07 |
| PRINT-06 | P1 | implemented / unverified | Full-sheet registration and compact one-inch targets: measure center-to-center and both axes on supported media, establish repeatability. | T04,T08 |
| SIG-01 | P1 | open | Rerender after corrected Path widths; validate brown card and both donut contours, preserve composition. | T09,F01 |
| SIG-02 | P1 | open | Match reference exports (full CONSUME, consistent fonts and extents); retain v3 as change detector, not golden truth. | F02,T09 |
| SIG-03 | P1 | open | Ordinary text slant; narrow red arched glyphs and correct outline while preserving exact red and accepted arches. | F03,F04 |
| SIG-04 | P1 | open | Headline CONSUME height/shear/softness/shadow; SO COOL taper/bounds/rotation, gradient coordinates and extrusion. | F05,F06; existing raw records |
| SIG-05 | P1 | open | End-to-end export and real artwork print on intended paper; check dimensions and visual fidelity, maintain approximation warnings. | PRINT-01,T09,T10 |
| PITCH-01 | P2 | discovery | Observe one representative session, capture parameters, candidate selection and no-match transition; determine minimum direct-print utility. | F07,F08 |
| PITCH-02 | P2 | discovery | Preserve source/settings and parent test, distinguish closest from confirmed; assess whether existing Lentigram project saves enough to avoid any new format. | F08,F09 |
| PITCH-03 | P2 | deferred implementation | Consider direct print of existing pitch PNG or generated test without persistent export; decide only after PITCH-01 and PRINT-05. Explicitly optional export. | F07,F08,PRINT-05 |
| PITCH-04 | P2 | discovery | Compare color and high-contrast targets with same pitch, geometry and lens; ask Avery which evaluation works, record ambiguity. | T11 |
| LENT-01 | P2 | discovery only | Inspect upcoming original project bytes read-only, identify container and embedded images/settings; determine if export adds real utility. | F09; no file received yet |
| LENT-02 | P3 | deferred | Native interlacing/authoring, full editor, replacement of Lentigram/Grape, new project format or comprehensive printer/lens profile system. | Explicit user decision and requirements |

## Architectural constraints

Today `Output` still accepts `PmwScene`; a generic physically dimensioned renderable interface is a **proposal**, not implemented. If later adding a raster/pitch source, keep it independent of PMW parsing and reuse physical print placement without fabricating a SIG. Resolve image physical dimensions explicitly (user/project metadata, validated PNG pHYs/DPI); pixel count alone is insufficient. Keep source files immutable, never silently stretch, surface approximation and driver limitations, preserve the known-working ordinary Print path. Do not add a novel session format if existing Lentigram settings are sufficient. Use existing fixtures before asking for new ones; avoid artwork-specific heuristics. See detailed fidelity IDs CON-01–05 and CIG-01–08 in `fidelity-backlog.md`.

See `test-matrix.md` for test and fixture IDs, evidence to collect, and decision gates; `assistant-handoff.md` for continuation procedure.
