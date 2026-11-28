#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
mkdir -p "$tmp/bin" "$tmp/bundle/platforms" "$tmp/mock" "$tmp/real"
for dll in libgcc_s_seh-1.dll libstdc++-6.dll libwinpthread-1.dll libgobject-2.0-0.dll libglib-2.0-0.dll libgsf-1-114.dll libxml2-16.dll libiconv-2.dll; do
    touch "$tmp/real/$dll"
    ln -s "$tmp/real/$dll" "$tmp/bin/$dll"
done
touch "$tmp/bundle/app.exe" "$tmp/bundle/platforms/qwindows.dll"
cat > "$tmp/mock/objdump" <<'MOCK'
#!/usr/bin/env bash
case "${2##*/}" in
    app.exe) printf '\tDLL Name: LIBGSF-1-114.DLL\r\n\tDLL Name: KERNEL32.dll\r\n';;
    libgsf-1-114.dll) printf '\tDLL Name: libxml2-16.dll\r\n';;
    libxml2-16.dll) printf '\tDLL Name: libiconv-2.dll\r\n';;
    libiconv-2.dll) printf '\tDLL Name: libgsf-1-114.dll\r\n';;
esac
MOCK
chmod +x "$tmp/mock/objdump"
PATH="$tmp/mock:$PATH" bash tools/collect-windows-dlls.sh "$tmp/bin" "$tmp/bundle"
for dll in "$tmp/bin/"*.dll; do
    result="$tmp/bundle/${dll##*/}"
    [[ -f $result && ! -L $result ]]
done
[[ ! -e $tmp/bundle/KERNEL32.dll ]]
rm "$tmp/bin/libgcc_s_seh-1.dll"
if PATH="$tmp/mock:$PATH" bash tools/collect-windows-dlls.sh "$tmp/bin" "$tmp/bundle"; then
    echo 'Expected missing runtime failure' >&2; exit 1
fi
echo 'DLL collector tests passed.'
