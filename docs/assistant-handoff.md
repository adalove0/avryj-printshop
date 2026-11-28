# Assistant continuation checkpoint — avryj-printshop

Date: 2026-11-28. This supersedes the planning/status portions of the older Printworks handoff. Read `requirements.md`, `test-matrix.md`, `fidelity-backlog.md`, `formats/pmw-format.md` and README before making changes. Historical handoff in the continuation archive provides detailed binary research; current code and latest user checkout take precedence over historical descriptions. This checkpoint is requirements-only: no new feature code or claims of fresh native validation.

## Context and working agreement

Ada develops C++20/Qt on Fedora Atomic Sway, toolbox `printdev`, repo `~/dev/avryj-printshop` (formerly `printworks`). GitHub URL user provided: https://github.com/adalove0/avryj-printshop. Avery is the artist/Windows Surface user and practical QA. User prefers lowercase conversational prose, meaningful coordinated patches or Git bundles rather than many snippets, general mechanisms rather than art-specific hacks. Do not distribute artist assets or fonts without permission. User already has work committed; never overwrite their current tree. Ask for actual latest checkout/commit when code work needs it. No assumption latest offered bundle was merged/pushed. Source snapshot at this checkpoint descends from d54ec61; see archive manifest for exact docs commit. Live GitHub was not queried for this planning task.

## Revision and validation ledger

| Commit | Purpose | Evidence/status |
|---|---|---|
| b6116c8 | Better arches, v3 user baseline | User built/rendered and supplied inspection and original exports. |
| ff5fa4d | Dedup fixtures, visual tooling, Path widths in points, stroke-free inch calibration, Windows build | 95 distinct binary documents retained; independent checker and Python tests passed; stroke correction awaits visual rerender. |
| cdef39d | Rename to avryj-printshop / avryj_printshop namespace | Windows build and physical print subsequently reported working; runtime DLLs initially missing outside MSYS2. |
| cbbba5d | GUI subsystem, staged portable packaging, graphical update shortcuts | Shell simulation tests reported passed; actual Surface GUI/standalone package pending. |
| 94ea36f | Startup update notice, Help check, built revision vs remote | Local git probe tests reported passed; Qt/Windows GUI pending. |
| d54ec61 | Precision placement, printer diagnostics, compact square and letter registration | Native compile not performed by assistant; precision C++ geometry/PDF tests written; hardware acceptance pending. |
| This checkpoint | Requirements, matrix, handoff, links | Docs only. No application behavior changes. |

One-inch physical print was exact per Ada on Nov 28. No numeric readings or driver settings provided. Do not infer registration, photo mode or whole-page accuracy. Initial Windows DLL failures libgcc_s_seh-1, libgobject, libgsf; launcher with `C:\msys64\ucrt64\bin` on PATH was proposed. User reported successful print, not which fix was used. Revised staged packaging unverified on her machine.

## Current scope (critical correction)

`.sig` is Print Shop 21 artwork; lenticulars are made in Lentigram and Grape, separate apps. Project extension reported `.lenticular`, not yet inspected. Avery says Lentigram embeds component files/settings; only settings generally needed to revisit experiments. Direct PNG printing via some apps changes dimensions; IrfanView prints correctly. PDF conversion workaround creates redundant files; direct pitch-sheet printing would be useful. Pitch test live observation: if no exact alignment, closest candidate becomes next base; color test hard to judge. Lens applied after printing on Letter glossy. Canon MG2522 driver restricts glossy sizes (documented supported modes in README). Do not treat full-letter glossy as solved by new precision placement. Native lenticular authoring, replacement of existing tools and comprehensive profile subsystem deferred. Requirements collection now, not feature implementation. A Lentigram sample was promised but not received at checkpoint.

## Reproducibility / commands

Fedora in toolbox: `cmake --preset debug && cmake --build --preset debug && ctest --preset debug`. CLI `./build/debug/avryj-printshop-cli` and GUI `./build/debug/avryj-printshop`. `python3 tools/verify_binary.py tests/fixtures`; `python3 tools/test_compare_render.py`; `python3 tools/render_regression.py` (requires native build; `--baseline-as-candidate` tests tooling only). Art references original PNGs in `tests/reference/original`, current freeze in `tests/reference/baseline-v3`, manifest documents crops/fonts. Original CONSUME XP export only background (selected objects), 1652×1916; cigarettes full but differing printable canvas 1203×1578; v3 both 1350×1800 nominal 180 DPI. Originals preview-only. Source archives contain 95 unique SIGs; older checkpoint contained 96 instances and duplicates. Original archival files remain in old checkpoint. Never claim pixel-perfect fidelity from a v3 match. All future comparison scores must identify region and resampling.

Windows: MSYS2 UCRT64, install packages per README; repo `%USERPROFILE%\dev\avryj-printshop`; `bash tools/build-windows.sh`; staged portable `build/windows-release/portable/avryj-printshop`; graphical desktop shortcuts via `tools/windows-desktop.ps1 -InstallShortcuts`. Existing working app should remain if compile/test fails. No command line for Avery after setup. Check installed `build-revision.txt`, not local HEAD, to detect updates. Read actual scripts before editing.

Original Print Shop XP offline lab VM `printshop-lab`, shut down before `sudo virt-copy-in -d printshop-lab FILE /fixtures` or `sudo virt-copy-out -d printshop-lab /fixtures DEST`; `C:\fixtures` must exist. Capture full original exports and font/driver metadata, avoid selection-only. Original formats and reverse engineering in `formats/pmw-format.md` and historical handoff. Original proprietary software/font binaries not part of this checkpoint. Native Qt/libgsf dependencies were unavailable in earlier assistant container; attempt/verify when needed, never claim native tests merely from structural checks. Preserve user report vs direct tool evidence vs inferred interpretation.

## Next assistant procedure

1. Read these three docs, then exact latest repo if provided. Check branch/commit and reconcile rather than reapplying stale bundles. If user sends the Lentigram file, inspect its bytes read-only and add evidence to backlog; do not assume extension/container or start editor development.
2. Work in priority order unless user changes it: validate Windows and physical baseline; printer diagnostics/control comparison; current visual rerender and remaining `.sig` effects. Gather targeted fixtures only as necessary. Preserve accepted layout, exact colors and ordinary Print geometry. Use existing regression infrastructure.
3. For pitch work, observe one session and determine what the existing project already retains; consider direct print from existing PNG as smallest feature only after evidence. Do not invent exact pitch range, lens LPI, colors, software UI or workflow. A nearest candidate is not a confirmed pitch. Record ambiguity.
4. When delivering code, make actual changes against current source and verify integration; separate native compilation, independent checkers, simulated tests and hardware tests. Provide a verified bundle/patch if useful. Update requirements statuses only from evidence.
5. If context is restarted, upload the continuation ZIP and any newer actual repo/project fixture. The archive includes the source snapshot and historical research handoff; no need to rehash previous conversations. Keep prior raw research archive if desired for historical provenance. User is explicitly prioritizing requirements collection and avoiding scope creep.
