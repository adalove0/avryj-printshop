#!/usr/bin/env bash
# Run from any directory in MSYS2 UCRT64, not the MSYS shell.
set -euo pipefail
[[ ${MSYSTEM:-} == UCRT64 ]] || { echo 'Run this in MSYS2 UCRT64.' >&2; exit 1; }
cd "$(dirname "$0")/.."
build=build/windows-release
bundle="$build/portable/avryj-printshop"
cmake -S . -B "$build" -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build "$build" --parallel 2
ctest --test-dir "$build" --output-on-failure
rm -rf -- "$bundle"
mkdir -p "$bundle"
cp "$build/avryj-printshop.exe" "$build/avryj-printshop-cli.exe" "$bundle/"
windeployqt6 --release --no-translations "$bundle/avryj-printshop.exe"
# Offscreen platform for the CLI; ensure platform and image plugins are present.
plugins="$MINGW_PREFIX/share/qt6/plugins"
mkdir -p "$bundle/platforms" "$bundle/imageformats"
cp "$plugins/platforms/qwindows.dll" "$plugins/platforms/qoffscreen.dll" "$bundle/platforms/"
cp "$plugins/imageformats/qjpeg.dll" "$bundle/imageformats/"
printf '[Paths]\nPlugins=.\n' > "$bundle/qt.conf"
# windeployqt does not necessarily collect third-party libraries. Recursively
# traverse PE import tables of all EXEs and DLLs, including Qt plugins.
# System DLLs not present in the UCRT64 prefix are left to Windows.
declare -A available seen
while IFS= read -r -d '' f; do
    name=${f##*/}; available[${name,,}]=$f
done < <(find "$MINGW_PREFIX/bin" -maxdepth 1 -type f -iname '*.dll' -print0)
mapfile -d '' -t queue < <(find "$bundle" -type f \( -iname '*.dll' -o -iname '*.exe' \) -print0)
for ((i=0; i<${#queue[@]}; i++)); do
    f=${queue[i]}
    [[ -z ${seen[$f]+x} ]] || continue
    seen[$f]=1
    imports=$(objdump -p "$f")
    while IFS= read -r name; do
        key=${name,,}
        [[ -n ${available[$key]+x} ]] || continue
        src=${available[$key]}
        dest="$bundle/${src##*/}"
        if [[ ! -f $dest ]]; then cp "$src" "$dest"; fi
        queue+=("$dest")
    done < <(printf '%s\n' "$imports" | awk '/DLL Name:/ {print $3}' | tr -d '\r')
done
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
printf 'Portable bundle: %s\n' "$bundle"
