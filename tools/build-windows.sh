#!/usr/bin/env bash
# Run from any directory in MSYS2 UCRT64, not the MSYS shell.
set -euo pipefail
[[ ${MSYSTEM:-} == UCRT64 ]] || { echo 'Run this in MSYS2 UCRT64.' >&2; exit 1; }
cd "$(dirname "$0")/.."
source_revision() { git rev-parse --verify HEAD 2>/dev/null || printf 'unknown\n'; }
revision=$(source_revision)
build=build/windows-release
final="$build/portable/avryj-printshop"
cmake -S . -B "$build" -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build "$build" --parallel 2
ctest --test-dir "$build" --output-on-failure
# Keep the last working installation until the replacement passes smoke tests.
mkdir -p "$build/portable"
stage=$(mktemp -d "$build/portable/.stage.XXXXXX")
bundle="$stage/avryj-printshop"
cleanup() {
    if [[ -d $stage/previous ]]; then
        echo "Previous installation retained at $stage/previous" >&2
    else
        rm -rf -- "$stage"
    fi
}
trap cleanup EXIT
mkdir -p "$bundle"
printf '%s\n' "$revision" > "$bundle/build-revision.txt"
cygpath -w / > "$bundle/msys-root.txt"
cp "$build/avryj-printshop.exe" "$build/avryj-printshop-cli.exe" "$bundle/"
echo "Deploying Qt libraries into $bundle"
windeployqt6 --release --no-translations "$bundle/avryj-printshop.exe"
# Offscreen platform for the CLI; ensure platform and image plugins are present.
plugins="$MINGW_PREFIX/share/qt6/plugins"
mkdir -p "$bundle/platforms" "$bundle/imageformats"
cp "$plugins/platforms/qwindows.dll" "$plugins/platforms/qoffscreen.dll" "$bundle/platforms/"
cp "$plugins/imageformats/qjpeg.dll" "$bundle/imageformats/"
# TIFF is optional on existing managed installs; expose only installed codecs.
if [[ -f "$plugins/imageformats/qtiff.dll" ]]; then cp "$plugins/imageformats/qtiff.dll" "$bundle/imageformats/"; fi
printf '[Paths]\nPlugins=.\n' > "$bundle/qt.conf"
echo "Collecting native runtime libraries"
bash tools/collect-windows-dlls.sh "$MINGW_PREFIX/bin" "$bundle"
if [[ -d tests/fixtures ]]; then
    fixture=$(find tests/fixtures -type f -iname '1x1_filled_rect.sig' -print -quit)
    if [[ -n $fixture ]]; then cp "$fixture" "$bundle/1x1_filled_rect.sig"; fi
fi
cat > "$bundle/READ-ME.txt" <<'NOTE'
avryj-printshop - experimental Windows x64 build
Extract the entire folder before launching avryj-printshop.exe.
File > Open calibration sheet (1 inch) opens a stroke-free test target.
File > Print: select US Letter portrait, actual size / 100%, no fit to page.
Measure the printed square: expected 25.4 mm on both axes.
The optional 1x1_filled_rect.sig has a serialized outline; use the built-in
calibration sheet, not the outlined fixture, for edge-to-edge measurement.
If printing is rejected, record the exact error; do not bypass sizing checks.
NOTE
pacman -Q > "$bundle/build-packages.txt"
echo "Testing staged application with MSYS2 removed from PATH"
# Test the actual staged binary with no MSYS2 libraries on PATH.
# Absolute Windows arguments avoid MSYS2 path rewriting in this test.
winroot=$(cygpath -u "${SYSTEMROOT:-C:\\Windows}")
calibration=$(cygpath -w "$PWD/$stage/calibration.pdf")
fixture_pdf=$(cygpath -w "$PWD/$stage/fixture.pdf")
fixture_win=$(cygpath -w "$PWD/$bundle/1x1_filled_rect.sig")
raster_png=$(cygpath -w "$PWD/$stage/raster.png")
raster_jpg=$(cygpath -w "$PWD/$stage/raster.jpg")
(
    export PATH="$winroot/System32:$winroot"
    export MSYS2_ARG_CONV_EXCL='*'
    unset QT_PLUGIN_PATH QT_QPA_PLATFORM_PLUGIN_PATH
    "$bundle/avryj-printshop-cli.exe" --calibration "$calibration"
    [[ -s $stage/calibration.pdf ]]
    "$bundle/avryj-printshop-cli.exe" --calibration "$raster_png" --dpi 72
    "$bundle/avryj-printshop-cli.exe" "$raster_png" --convert "$raster_jpg"
    [[ -s $stage/raster.jpg ]]
    if [[ -f $bundle/1x1_filled_rect.sig ]]; then
        "$bundle/avryj-printshop-cli.exe" "$fixture_win" --export "$fixture_pdf" --allow-approximate
        [[ -s $stage/fixture.pdf ]]
    fi
)
# Refuse to label a package with a revision that changed during the build.
[[ $(source_revision) == "$revision" ]] || { echo "HEAD changed during build" >&2; exit 1; }
# Windows may lock running EXEs/DLLs. Close the application before rebuilding.
if [[ -e $final ]]; then mv -- "$final" "$stage/previous"; fi
if ! mv -- "$bundle" "$final"; then
    if [[ -d $stage/previous ]]; then mv -- "$stage/previous" "$final"; fi
    exit 1
fi
rm -rf -- "$stage/previous"
printf 'Portable bundle: %s\n' "$final"
