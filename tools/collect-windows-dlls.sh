#!/usr/bin/env bash
# Collect PE imports recursively from the UCRT64 bin directory.
set -euo pipefail
[[ $# == 2 ]] || { echo 'Usage: collect-windows-dlls.sh PREFIX_BIN BUNDLE' >&2; exit 2; }
bin=$1; bundle=$2
[[ -d $bin && -d $bundle ]]
declare -A available seen
# Follow MSYS2 symlinks; copying the link itself is not sufficient on Windows.
while IFS= read -r -d '' f; do
    name=${f##*/}; available[${name,,}]=$f
done < <(find -L "$bin" -maxdepth 1 -type f -iname '*.dll' -print0)
# These are required by the current toolchain and decoder. Explicitly seed
# them so a missed import cannot silently produce a broken package.
for name in libgcc_s_seh-1.dll libstdc++-6.dll libwinpthread-1.dll \
            libgobject-2.0-0.dll libglib-2.0-0.dll; do
    [[ -n ${available[$name]+x} ]] || { echo "Required runtime missing: $name" >&2; exit 1; }
    cp -L -- "${available[$name]}" "$bundle/$name"
done
found_gsf=0
for name in "${!available[@]}"; do
    if [[ $name == libgsf-1-*.dll ]]; then
        cp -L -- "${available[$name]}" "$bundle/$name"
        found_gsf=1
    fi
done
[[ $found_gsf == 1 ]] || { echo 'Required libgsf runtime missing' >&2; exit 1; }
mapfile -d '' -t queue < <(find "$bundle" -type f \( -iname '*.dll' -o -iname '*.exe' \) -print0)
for ((i=0; i<${#queue[@]}; i++)); do
    f=${queue[i]}
    [[ -z ${seen[$f]+x} ]] || continue
    seen[$f]=1
    imports=$(objdump -p "$f")
    while IFS= read -r name; do
        key=${name,,}
        [[ -n ${available[$key]+x} ]] || continue # system DLLs remain in Windows
        src=${available[$key]}
        dest="$bundle/${src##*/}"
        if [[ ! -f $dest ]]; then cp -L -- "$src" "$dest"; fi
        queue+=("$dest")
    done < <(printf '%s\n' "$imports" | tr -d '\r' | awk 'tolower($1)=="dll" && tolower($2)=="name:" {print $3}')
done
printf 'Collected %s PE files (including Qt plugins).\n' "${#seen[@]}"
