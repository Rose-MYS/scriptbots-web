#!/usr/bin/env bash
set -eu -o pipefail

root=$(cd "$(dirname "$0")/.." && pwd)
exe=${1:-"$root/build/headless"}
if [[ $# == 0 && -x "$exe.exe" ]]; then
    case "$OSTYPE" in msys*|cygwin*) exe="$exe.exe" ;; esac
fi

for mode in shared-baseline shared-baseline-interventions; do
    baseline="$root/tests/$mode"
    args=()
    if [[ $mode == *-interventions ]]; then args+=("$root/tests/interventions/basic.txt"); fi

    for seed in 1 2 3; do
        if ! "$exe" "$seed" 2000 200 "${args[@]}" | diff --strip-trailing-cr -u "$baseline/seed-$seed.txt" -; then
            echo "FAIL seed=$seed" >&2
            exit 1
        fi
        echo "PASS $mode seed=$seed steps=2000 every=200"
    done
done
