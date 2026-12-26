#!/usr/bin/env bash
set -euo pipefail

root=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
cd "$root"
jobs=${ATHENA_WSL_JOBS:-8}
case "$jobs" in
    ''|*[!0-9]*)
        printf 'ATHENA_WSL_JOBS must be a positive integer\n' >&2
        exit 2
        ;;
esac
if (( jobs < 1 )); then
    printf 'ATHENA_WSL_JOBS must be a positive integer\n' >&2
    exit 2
fi

total_start=$SECONDS
directories=(
    wsl-gcc
    wsl-clang
    wsl-gcc-release
    wsl-clang-release
    wsl-gcc-asan
    wsl-clang-asan
)
for directory in "${directories[@]}"; do
    start=$SECONDS
    printf '=== %s: configure/build/test ===\n' "$directory"
    cmake -S . -B "build/$directory"
    cmake --build "build/$directory" -j "$jobs"
    if [[ $directory == *-asan ]]; then
        ASAN_OPTIONS=detect_leaks=1 UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1 \
            ctest --test-dir "build/$directory" --output-on-failure -j4
    else
        ctest --test-dir "build/$directory" --output-on-failure -j4
    fi
    printf '=== %s completed in %s seconds ===\n' "$directory" "$((SECONDS-start))"
done
python3 tools/check_manifests.py
printf 'WSL matrix completed in %s seconds\n' "$((SECONDS-total_start))"
