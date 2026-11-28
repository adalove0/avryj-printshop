# avryj-printshop

An experimental, read-only decoder and physical output tool for legacy Print
Shop `.sig` artwork. This source update retains the original C++20 / Qt 6.5+
/ libgsf stack and CMake presets. PMW is the only implemented format so far.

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
raster images and may depend on the font backend. Print requires matching paper
and a printable area containing the artwork; there is no automatic fit-to-page.
The native driver may still have settings outside avryj-printshop' control.

The preview displays the entire physical sheet, with object bounds off by
default. File > Export and File > Print are available; View > Document
information lists fidelity warnings.

## Tests

`ctest --preset debug` executes two offscreen tests: synthetic output geometry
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

For Windows use the manual `avryj-printshop Windows` GitHub Actions workflow or
run `bash tools/build-windows.sh` inside MSYS2 UCRT64. The workflow installs
Qt6, libgsf and the native compiler, runs CTest, bundles dependent DLLs and
smoke-tests a calibration export and a SIG export without MSYS2 on PATH.
Give the user the entire portable artifact, not just the EXE. These experimental
builds are unsigned and the first native Windows build remains unverified.
Keep the artwork fixtures private unless their artist approves distribution;
public distribution also requires dependency-license review.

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
