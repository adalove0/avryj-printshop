# Printworks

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
./build/debug/printworks path/to/document.sig
./build/debug/printworks-cli path/to/document.sig --scene
./build/debug/printworks-cli path/to/document.sig --layout
./build/debug/printworks-cli path/to/document.sig --warnings
./build/debug/printworks-cli path/to/document.sig --export output.pdf
./build/debug/printworks-cli path/to/document.sig --export output.png --dpi 600
./build/debug/printworks-cli path/to/document.sig --export output.svg --canvas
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
The native driver may still have settings outside Printworks' control.

The preview displays the entire physical sheet, with object bounds off by
default. File > Export and File > Print are available; View > Document
information lists fidelity warnings.

## Tests

`ctest --preset debug` executes two offscreen tests: synthetic output geometry
and corpus decode/raster smoke test. The corpus test finds local `.sig` files
recursively beneath `tests/fixtures` and skips if none are present. Fixtures
are deliberately not redistributed in the source archive; retain your existing
fixture tree. Run the independent binary checker on raw files or ZIP archives:

```sh
python3 tools/verify_binary.py tests/fixtures
```

See `docs/formats/pmw-format.md` and `docs/update-notes.md` for format findings,
verification status and known gaps. Keep original documents; no save-back or
editing of the `.sig` format is implemented.
