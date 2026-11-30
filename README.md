# avryj-printshop

An experimental, read-only decoder and physical output tool for legacy Print
Shop `.sig` artwork. This source update retains the original C++20 / Qt 6.5+
/ libgsf stack and CMake presets. The planned v1 is an artist file manipulation toolchain: faithful SIG reading first, improved printing second, unified import/export third. The major experimental workflow revision adds PNG/JPEG/single-image TIFF input (codec-dependent), export controls and multi-item sheets. Native acceptance is pending; do not treat this as a validated release.

## Planning and research

- [Design review implementation and release checklist](docs/design-review-implementation.md) — new behavior, limits, and both reviews.
- [Requirements and prioritized backlog](docs/requirements.md) — current scope and observed artist workflow.
- [Acceptance tests and fixture matrix](docs/test-matrix.md) — next evidence to collect.
- [Assistant handoff](docs/assistant-handoff.md) — current status and continuation instructions.
- [Format capability roadmap](docs/format-roadmap.md) — planned input/output directions, loss policy and staged conversion work.
- [Lentigram sample evidence](docs/lentigram-evidence.md) — read-only XML and PNG/PDF findings, with private archive inventory and hashes.
- [Detailed fidelity backlog](docs/fidelity-backlog.md) — existing PMW findings.

Lenticular authoring is out of scope for now; Lentigram/Grape are separate workflows.

## Build on Fedora (inside your existing printdev toolbox)

```sh
sudo dnf install qt6-qtbase-devel qt6-qtsvg-devel libgsf-devel cmake ninja-build gcc-c++
cmake --preset debug
cmake --build --preset debug
ctest --preset debug
```

The CMake preset uses Qt 6.5 or newer. No new external library beyond the
existing Qt components is required. The output library requires Qt Svg, and
physical printing requires Qt PrintSupport.

## Use

```sh
./build/debug/avryj-printshop path/to/document.sig
./build/debug/avryj-printshop-cli path/to/document.sig --scene
./build/debug/avryj-printshop-cli path/to/document.sig --layout
./build/debug/avryj-printshop-cli path/to/document.sig --warnings
./build/debug/avryj-printshop-cli path/to/document.sig --export output.pdf
./build/debug/avryj-printshop-cli path/to/document.sig --export output.png --dpi 600
./build/debug/avryj-printshop-cli path/to/document.sig --export output.svg --canvas
```

If the document uses unsupported/provisional features or missing fonts, the
output commands refuse by default. Review `--warnings` and explicitly add
`--allow-approximate` if acceptable. The desktop asks for approval instead.
CLI rendering uses Qt's offscreen platform by default; no display is needed.

Full paper is the default; `--canvas` exports the artwork region alone, without
nominal margins. PNG includes dots-per-meter metadata. PDF uses the exact-match
Qt page-size request, subject to Qt's page-unit rounding. SVG uses 10 logical
pixels per millimeter, with integer viewport rounding. SVG/PDF can still embed
raster images and may depend on the font backend. Ordinary Print requires matching paper
and a printable area containing the artwork. Precision print permits placing the
source on a different driver-supported page. Precision mode defaults to 100%; explicit scale or Fit within printable area can change the printed size. Neither mode silently fits to page.
The native driver may still have settings outside avryj-printshop's control.

The workspace has collapsible folder and document-information docks, viewer-local zoom,
Ctrl+wheel and units in the properties dock. View > Preferences controls default units
and the large raster buffer warning. File > Export lets you set physical dimensions,
DPI, destination, resampling, JPEG quality and raster profile assignment/conversion. A persistent artwork preview reflects the selected source area and aspect ratio; it is not a full-resolution encoder proof.
The default keeps original raster pixel dimensions (no resampling); JPEG and explicit
color conversions can still change samples. Source files remain untouched. PNG density
is read from pHYs; JPEG JFIF/EXIF and baseline TIFF IFD0 absolute density are also read.
Missing, conflicting or unsupported density requires confirmation rather than assuming screen DPI.
Batch conversion defaults to asking for missing physical sizes, with explicit suggested-size
or skip policies; existing destinations are never overwritten. Rendering warnings can be
reviewed once for the batch, and actual encoded output sizes are reported. File > Multi-item precision sheet opens the layout preview first and lets
you place/duplicate/resize items, drag or snap (with independent visible gridlines), arrange or explicitly shrink/clip, and fill
with copies. Driver capabilities are not bypassed. Full details and limitations in
[design review implementation](docs/design-review-implementation.md).

Developer-only reproducible raster conversion:

```sh
./build/debug/avryj-printshop-cli source.png --convert output.pdf
./build/debug/avryj-printshop-cli source.jpg --convert output.png --size-mm 180 120
./build/debug/avryj-printshop-cli source.png --convert output.jpg --dpi 300
```

`--convert` refuses existing destinations. `--dpi` explicitly resamples; without it
raster inputs keep source pixel dimensions. TIFF requires the optional Qt imageformats
plugin (`qt6-qtimageformats` on Fedora; `mingw-w64-ucrt-x86_64-qt6-imageformats` on MSYS2).
Existing Windows installations without TIFF can still build and use other formats.
Print diagnostics contain session-local app-reported errors/submissions; not hardware proof.
Help > Print troubleshooting log shows a bounded, persistent local operation trace
for printer-dialog and precision-preview failures, even after restarting. It records
fixed operation labels and timestamps, not printer names, filenames or network details.
No automatic upload. A last checkpoint identifies a region to investigate, not a crash stack.

## Tests

`ctest --preset debug` executes three offscreen tests: synthetic output geometry, artwork-workflow (raster/profile/sheet tests),
and corpus decode/raster smoke test. The corpus test finds local `.sig` files
recursively beneath `tests/fixtures` and skips if none are present. The private research checkout contains the deduplicated fixture corpus.
Do not redistribute artist-owned fixtures without permission. Run the independent binary checker on raw files or ZIP archives:

```sh
python3 tools/verify_binary.py tests/fixtures
```

See `docs/formats/pmw-format.md` and `docs/update-notes.md` for format findings,
verification status and known gaps. Keep original documents; no save-back or
editing of the `.sig` format is implemented.

## Visual fidelity regression

The two original Print Shop PNG exports are preserved unchanged in
`tests/reference/original`; their region/font limitations are recorded in
`tests/reference/manifest.json` and `docs/fidelity-backlog.md`. They are
preview-only, not registered golden images. The v3 avryj-printshop PNGs and scene
logs in `tests/reference/baseline-v3` are a change-detection baseline.

```sh
sudo dnf install python3-pillow
python3 tools/test_compare_render.py
python3 tools/render_regression.py
```

The last command regenerates the artwork at 180 DPI and writes PNGs, scene
and warning logs, overlays, difference maps, regional scores and side-by-side
previews under `build/visual-regression/`. Generated data is not tracked.
`--baseline-as-candidate` exercises the tool without the compiled application.
For an isolated Python environment, install `tools/requirements.txt`.
For a no-Pillow capture of existing typography and graphic controls, run
`python3 tools/collect_fidelity_evidence.py`; see
[graphic VIEW research](docs/graphic-view-research.md).
A zero difference from v3 does not mean correct reproduction of Print Shop.
A larger difference may be an improvement. No automated fidelity threshold is
imposed. For individual comparisons:

```sh
python3 tools/compare_render.py reference.png candidate.png --out build/comparison
```

Different extents yield no score unless explicit crops/resampling are provided.
`--preview-only` disables scoring even when images are the same size. See
`--help` for options.

## Physical calibration and Windows builds

File > Open calibration sheet (1 inch) creates a native stroke-free square
on US Letter, independent of any SIG file. Print it at actual size, with no
fit-to-page or borderless expansion; measure both axes. CLI equivalent:

```sh
./build/debug/avryj-printshop-cli --calibration calibration.pdf
./build/debug/avryj-printshop-cli --calibration calibration.png --dpi 300
```

The older one-inch SIG has an outline, so it is not a clean edge-to-edge
calibration target. The built-in sheet only tests the physical output pipeline.

Avery reported an exact physical calibration print on 2026-11-28 using her
Windows Surface and printer. This validates the one-inch target on that setup,
not all printers, paper sizes, or full-artwork/lenticular tolerances.

## Precision printing and lenticular registration

**File > Print preview** (Ctrl+P) opens the artwork preview and placement controls first.
Choose **Printer settings…** to select the native printer, paper and media.
Then choose the artwork canvas (without original document margins) or
full document paper, and center, align to the printable top-left, or enter a
custom source origin in millimeters from the physical sheet edge. The preview
shows the driver-reported printable rectangle and original-sized artwork. The
print button is disabled if the source extends outside the selected page or the
canvas exceeds its reported printable area. No implicit resize or crop is
performed. The separate **Original document print (native dialog)…** command keeps the original strict paper-size check.
Disable driver fit-to-page, scaling and borderless expansion yourself; the Qt
layout cannot prove what the driver or printer actually does to a job.

**Help > Printer diagnostics** shows the default configuration for an installed
printer. The diagnostics button in Precision print shows the selected job's
Qt-reported page, printable rectangle, minimum margins, logical DPI, and the
printer's advertised sizes and resolutions. Copy the report without a terminal.
These are not a raw Windows DEVMODE or a matrix of accepted media combinations;
record the selected media, driver scaling and driver version separately.

**File > Open movable one-inch calibration target** creates a one-inch canvas
that can be placed on any sufficiently large supported page using Precision
print. Measure both axes on the intended photo media using the real driver
settings. **File > Open Letter registration sheet (6 x 8 inches)** adds eight
crosshair marks to the original stroke-free one-inch square. Print on Letter
using ordinary Print; measure the center-to-center spans of 152.4 mm (6 in)
horizontally and 203.2 mm (8 in) vertically, plus the square and both diagonals.
Compare distances at multiple rows/columns and record the paper/driver settings.
Neither target corrects printer distortion or lens pitch automatically.

Avery's Canon PIXMA MG2522 uses 8.5 x 11 inch glossy photo paper with the lens
attached after printing. Canon's MG2500 documentation explicitly limits its
photo media modes to 4 x 6 (glossy) or 4 x 6 / 5 x 7 (Glossy II). See
[Canon support code 4102](https://ij.manual.canon/ij/webmanual/ErrorCode/MG2500%20series/EN/ERR/4102.html)
and [paper load limits](https://ij.manual.canon/ij/webmanual/Manual/W/MG2500%20series/EN/BG/bg-loading1610.html).
Precision printing does **not** unlock unsupported Letter/glossy combinations,
modify the driver, misdeclare media, or extend the physical print area. Use
only a supported media/size combination; full-Letter glossy is an open printer
capability issue. Canon's nominal Letter printable area is 203.2 x 259.7 mm
(8.00 x 10.22 in), not the entire sheet. See
[Canon Letter printable area](https://ij.manual.canon/ij/webmanual/Manual/W/MG2500%20series/EN/BG/bg-loading2030.html).
The application uses live Qt-reported margins rather than hardcoding these.

## Windows: install once, update from the desktop

### For Avery (after initial setup)

- **avryj-printshop**: open the application as usual. On launch, Printshop
  checks the tracked remote branch in the background. If a different revision
  is available, an **Update now / Later** prompt appears automatically. Choose
  **Update now** to close Printshop, show graphical update progress, and reopen
  it after a successful update. **Later** keeps the current build open and
  leaves an **Update available** button in the status bar. Help > Check for
  updates remains an optional manual check. An existing modal dialog is allowed
  to finish before the automatic offer appears.
  Offline startup is silent; printing does not depend on internet access.
- **Update Printshop** (fallback shortcut): close Printshop first, then double-click the updater.
  A small window shows progress while it pulls, builds, tests and packages the
  latest version. On success it offers to open Printshop. No terminal input
  is required. A failed build leaves the previous portable application in place
  under normal conditions; if a swap/rollback itself fails, the log identifies
  the retained backup. The failure dialog offers to open the logs for Ada.

### For the maintainer: first setup on Windows

Install MSYS2 from https://www.msys2.org/ (default `C:\msys64`). Open
**MSYS2 UCRT64**, run `pacman -Syu`, and restart that terminal and repeat the
update if requested. Install the build dependencies:

```sh
pacman -S --needed git \
  mingw-w64-ucrt-x86_64-gcc \
  mingw-w64-ucrt-x86_64-binutils \
  mingw-w64-ucrt-x86_64-cmake \
  mingw-w64-ucrt-x86_64-ninja \
  mingw-w64-ucrt-x86_64-pkgconf \
  mingw-w64-ucrt-x86_64-qt6-base \
  mingw-w64-ucrt-x86_64-qt6-svg \
  mingw-w64-ucrt-x86_64-libgsf
```

Clone only on a fresh setup; use the existing checkout otherwise:

```sh
cd "$(cygpath -u "$USERPROFILE")"
mkdir -p dev && cd dev
git clone --config core.autocrlf=false https://github.com/adalove0/avryj-printshop.git
cd avryj-printshop
bash tools/build-windows.sh
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "$(cygpath -w "$PWD/tools/windows-desktop.ps1")" -InstallShortcuts
```

If the repository requires authentication, configure the user's own read access
before installing the updater. The updater uses the current branch's configured
upstream, disables terminal credential prompts, and refuses tracked local
changes or non-fast-forward pulls. It never resets or force-pulls. Untracked
files that would be overwritten can also stop the pull. The PowerShell flag
applies only to this trusted local script invocation; it does not change the
machine's execution policy. No administrator privileges are needed for the
shortcuts. For a non-default MSYS2 location, supply `-MsysRoot` to the installer.

### Existing Windows checkout (one-time migration)

Close the application. In UCRT64, from the existing checkout:

```sh
git status
git pull --ff-only
bash tools/build-windows.sh
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "$(cygpath -w "$PWD/tools/windows-desktop.ps1")" -InstallShortcuts
```

Review and resolve any hand-edited tracked build script before pulling; do not
blindly discard changes. Manually copied DLLs in `build/` are not tracked and
will be replaced on successful packaging. Test the two desktop shortcuts before
retiring the earlier PATH-based launcher. Logs are in `build/update-logs/`.
The updater does not run pacman or change the toolchain automatically; Ada can
maintain MSYS2 separately if dependencies change. The shortcuts point into this
checkout, so reinstall them if it moves. Existing .lnk shortcuts can be refreshed; a directory
with the same name is never deleted automatically. If packaging fails, capture the log
from the last printed deployment stage. The smoke test deliberately removes MSYS2 from PATH,
so all cygpath conversions are performed before entering that test. Only pull from a trusted upstream:
updates execute the repository's build scripts and compiled code.

### Update reminders

The managed Windows bundle records `build-revision.txt` at build time and
`msys-root.txt` for its MSYS2 installation. The reminder compares that installed
revision (not the current checkout's HEAD) with the configured upstream using
`git ls-remote`. The probe does not fetch, pull, or change files. Only explicit
acceptance of the update offer launches the existing graphical updater. The
updater waits up to 30 seconds for the initiating Printshop process to exit,
refuses other running Printshop instances, and retains the existing build/test/
staged-deployment safeguards. An installed revision that is ahead of the remote does not
trigger a downgrade. A differing remote tip may be a rewritten branch; the
updater still enforces a fast-forward-only pull. Network or authentication
failures are silent at startup and reported in a manual check. Existing
non-interactive Git credentials are used; no separate GitHub API token is
needed. SSH uses batch mode. The probe runs with a bounded timeout. Standalone
ZIPs outside the managed checkout, source-only builds without Git metadata,
and Linux builds do not poll automatically.
Existing installations need one last update through their existing desktop
shortcut before the new automatic prompt is available. No shortcut reinstall is
needed if the managed checkout has not moved.
The revision stamp identifies the checkout's commit; use clean tracked sources
for release builds.

### Portable release / developer troubleshooting

`bash tools/build-windows.sh` configures, builds, runs CTest, deploys Qt,
collects compiler and libgsf/glib runtime DLLs recursively (including symbolic
links), and checks packaged calibration and SIG exports with a system-only PATH.
Only after those checks does it replace `build/windows-release/portable/avryj-printshop`.
Launch the EXE from that folder, not the raw build directory. Keep the app
closed during updates. The manual `avryj-printshop Windows` GitHub Actions
workflow can also produce a portable ZIP artifact; give the user the entire
folder, not just the EXE. The original Windows build ran successfully with
MSYS2 on PATH, but had missing DLLs in standalone launch. The revised collector
and graphical updater still need a native Windows acceptance test. If an update
fails, consult both log files (or run `bash tools/update-windows.sh` in UCRT64).
Builds are unsigned. Keep artist-owned fixtures private unless the artist
approves distribution; public distribution requires dependency-license review.

## Repository hygiene

The fixture cleanup retained every distinct SIG by SHA-256 and every extracted
archive member. `docs/fixture-cleanup.json` records original paths and verified
retained copies. Old v1/v2 generated comparisons remain in the original Git
commit; v3 is tracked under `tests/reference`. Build outputs and IDE state are
ignored. After merging the update, optionally run:

```sh
python3 tools/cleanup_local_artifacts.py           # dry run
python3 tools/cleanup_local_artifacts.py --apply   # verified duplicates only
```

No Git history is rewritten.

## Project rename

The former Printworks project is now `avryj-printshop`. The desktop and CLI
executables are `avryj-printshop` and `avryj-printshop-cli` (with `.exe` on
Windows). C++ consumers use the `avryj_printshop` namespace and
`<avryj-printshop/...>` public headers. The CMake library targets are
`avryj_printshop_core`, `avryj_printshop_export`, and `avryj_printshop_print`.
Reconfigure existing build directories and select the new desktop target in
Qt Creator. Existing SIG fixtures and visual reference images are unchanged.
The repository directory itself may retain its old name.

### Placement profiles and workflow review

In **Print preview**, use **Printer profiles…** to save named source-area,
anchor and offset settings, with optional notes about paper/media/resolution.
These are Avryj Printshop presets, not native printer-driver profiles. Use
**Printer settings…** to change actual driver choices; the preview checks the
resulting geometry without scaling. The reset button restores app placement.
The multi-item dialog supports physical size or percentage edits, adjustable
snap spacing and a live estimate of how many copies fit. Export can open the
batch queue with the loaded artwork and common format/resolution/destination;
batch preserves each source's own size. The raster color preview compares
working-space conversions in sRGB, not a calibrated printer proof.

Developer validation: `ctest --preset debug` includes the offscreen
`desktop-workflow` suite. It uses temporary settings and never prints to
hardware. See [GUI workflow polish](docs/gui-workflow-polish.md).

### Experimental lenticular pitch testing

**Tools → Lenticular pitch testing / Lentigram inspector** opens the preview-first tool independently of the current artwork. Choose pitch range/count, optical or experimental mechanical mode, B&W/color, lens orientation, physical target size and independent X/Y sampling DPI. Generate, choose Printer settings, then explicitly print at actual size (no fit or clipping). The printer driver may still resample; use known supported media, disable driver scaling and verify measurements. Record closest or accepted candidates and refine, restore or save a settings-only JSON session; optional PNG export is available. The read-only inspector imports test settings from the observed Lentigram XML schema without loading linked artwork. See [lenticular checkpoint](docs/lenticular-checkpoint.md) for experimental pattern limitations and acceptance steps. No interlacing or `.lentigram` editing is implemented.
