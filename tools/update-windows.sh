#!/usr/bin/env bash
# Invoked by the graphical Windows updater, or manually in UCRT64.
set -euo pipefail
[[ ${MSYSTEM:-} == UCRT64 ]] || { echo 'Run in UCRT64.' >&2; exit 1; }
cd "$(dirname "$0")/.."
if ! git diff --quiet || ! git diff --cached --quiet; then
    echo 'There are local tracked changes. Ask the maintainer to review them before updating.' >&2
    exit 1
fi
export GIT_TERMINAL_PROMPT=0
# No reset, forced checkout, or automatic package upgrades.
git pull --ff-only
git log -1 --oneline
bash tools/build-windows.sh
