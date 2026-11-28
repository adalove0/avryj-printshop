#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
probe="$PWD/tools/check-windows-updates.sh"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
export GIT_AUTHOR_NAME=Test GIT_AUTHOR_EMAIL=test@example.invalid
export GIT_COMMITTER_NAME=Test GIT_COMMITTER_EMAIL=test@example.invalid
export GIT_CONFIG_NOSYSTEM=1 GIT_CONFIG_GLOBAL=/dev/null
# Exercise real git against a disposable local remote. No internet required.
git init -q --bare --initial-branch=main "$tmp/remote.git"
git clone -q "$tmp/remote.git" "$tmp/publisher"
git -C "$tmp/publisher" commit -q --allow-empty -m initial
git -C "$tmp/publisher" push -q -u origin main
git clone -q "$tmp/remote.git" "$tmp/installed"
cd "$tmp/installed"
mkdir tools
cp "$probe" tools/
old=$(git rev-parse HEAD)
check() { [[ $(bash tools/check-windows-updates.sh "$1") == "$2" ]]; }
check "$old" current
git -C "$tmp/publisher" commit -q --allow-empty -m next
git -C "$tmp/publisher" push -q
new=$(git -C "$tmp/publisher" rev-parse HEAD)
check "$old" different
# The probe has not fetched the remote commit or changed HEAD/tracking refs.
[[ $(git rev-parse HEAD) == "$old" && $(git rev-parse origin/main) == "$old" ]]
if git cat-file -e "$new^{commit}" 2>/dev/null; then exit 1; fi
# Failed rebuild: sources pulled, but the running installed revision is old.
git pull -q --ff-only
check "$old" different
check "$new" current
# Local build ahead of origin should not prompt a downgrade.
git commit -q --allow-empty -m local
check "$(git rev-parse HEAD)" ahead
# Missing remote and malformed stamp cannot produce a successful result.
git remote set-url origin "$tmp/missing.git"
if bash tools/check-windows-updates.sh "$new" 2>/dev/null; then exit 1; fi
if bash tools/check-windows-updates.sh invalid; then exit 1; fi
git branch --unset-upstream
if bash tools/check-windows-updates.sh "$new" 2>/dev/null; then exit 1; fi
printf 'Update check tests passed.\n'
