#!/usr/bin/env bash
# Read-only probe for the installed revision. No fetch, pull, or rebuild.
set -euo pipefail
cd "$(dirname "$0")/.."
installed=${1:-}
[[ $installed =~ ^([0-9a-f]{40}|[0-9a-f]{64})$ ]] || exit 2
branch=$(git symbolic-ref --quiet --short HEAD) || exit 2
remote=$(git config --get "branch.$branch.remote") || exit 2
ref=$(git config --get "branch.$branch.merge") || exit 2
[[ -n $remote && $remote != . && $ref == refs/heads/* ]] || exit 2
# Use the same upstream as the updater, including existing credentials, but
# never ask for input during application startup.
export GIT_TERMINAL_PROMPT=0 GCM_INTERACTIVE=Never
export GIT_ASKPASS=/usr/bin/false SSH_ASKPASS_REQUIRE=never
export GIT_SSH_COMMAND='ssh -o BatchMode=yes'
line=$(timeout 12s git ls-remote --refs --exit-code -- "$remote" "$ref") || exit 3
IFS=$'\t' read -r tip returned_ref <<< "$line"
[[ $line != *$'\n'* && $returned_ref == "$ref" && $tip =~ ^([0-9a-f]{40}|[0-9a-f]{64})$ ]] || exit 3
if [[ $tip == "$installed" ]]; then
    printf 'current\n'
elif git merge-base --is-ancestor "$tip" "$installed" 2>/dev/null; then
    # A local build can be ahead of the published branch. Do not offer a downgrade.
    printf 'ahead\n'
else
    # A remote revision that is not present locally cannot be ancestry-checked
    # without fetching. The updater's ff-only pull remains the safety gate.
    printf 'different\n'
fi
