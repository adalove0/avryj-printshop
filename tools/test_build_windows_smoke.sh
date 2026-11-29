#!/usr/bin/env bash
# Linux simulation: the staged CLI can only use shell builtins after PATH is
# restricted. In particular cygpath must never run inside that scope.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
repo=$tmp/repo
mkdir -p "$repo/tools" "$repo/build/windows-release/portable/avryj-printshop" "$repo/tests/fixtures" "$tmp/bin" "$tmp/windows/System32" "$tmp/ucrt/share/qt6/plugins/platforms" "$tmp/ucrt/share/qt6/plugins/imageformats" "$tmp/ucrt/bin"
cp "$here/build-windows.sh" "$repo/tools/"
for cmd in cmake ctest windeployqt6 pacman; do printf '#!/bin/bash\nexit 0\n' > "$tmp/bin/$cmd"; done
cat > "$tmp/bin/cygpath" <<'MOCK'
#!/bin/bash
if [[ $1 == -u ]]; then printf '%s\n' "$2"; else printf '%s\n' "$2"; fi
MOCK
# stub collector: existing collector has its own independent tests
printf '#!/bin/bash\nexit 0\n' > "$repo/tools/collect-windows-dlls.sh"
chmod +x "$tmp/bin/"*
for dll in qwindows qoffscreen; do touch "$tmp/ucrt/share/qt6/plugins/platforms/$dll.dll"; done
touch "$tmp/ucrt/share/qt6/plugins/imageformats/qjpeg.dll" "$repo/tests/fixtures/1x1_filled_rect.sig"
cat > "$repo/build/windows-release/avryj-printshop-cli.exe" <<'MOCK'
#!/bin/bash
[[ ${FAIL_SMOKE:-0} != 1 ]] || exit 3
# No MSYS tools permitted during this test.
if command -v cygpath >/dev/null; then exit 4; fi
if [[ $1 == --calibration ]]; then printf 'artifact\n' > "$2"; else printf 'artifact\n' > "$3"; fi
MOCK
chmod +x "$repo/build/windows-release/avryj-printshop-cli.exe"
cp "$repo/build/windows-release/avryj-printshop-cli.exe" "$repo/build/windows-release/avryj-printshop.exe"
echo previous > "$repo/build/windows-release/portable/avryj-printshop/old-marker"
export PATH="$tmp/bin:$PATH" MSYSTEM=UCRT64 MINGW_PREFIX="$tmp/ucrt" SYSTEMROOT="$tmp/windows"
if FAIL_SMOKE=1 bash "$repo/tools/build-windows.sh"; then echo 'Failure not propagated' >&2; exit 1; fi
[[ -f "$repo/build/windows-release/portable/avryj-printshop/old-marker" ]]
bash "$repo/tools/build-windows.sh"
[[ ! -e "$repo/build/windows-release/portable/avryj-printshop/old-marker" ]]
[[ -x "$repo/build/windows-release/portable/avryj-printshop/avryj-printshop.exe" ]]
printf 'Restricted-PATH smoke test and prior-installation preservation passed.\n'
