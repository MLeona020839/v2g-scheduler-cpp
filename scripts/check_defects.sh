#!/usr/bin/env bash
# Proves that the test suite catches each planted defect.
#
# For every patch in defects/: copy the current code to a temporary folder,
# apply the patch (re-introducing the bug), build, run the tests, and
# EXPECT them to fail. If any bug survives the test suite, this script fails.
#
# Usage: scripts/check_defects.sh [path/to/existing/build]
#   Passing an existing build folder reuses its downloaded GoogleTest.
set -euo pipefail

repo_root="$(cd "$(dirname "$0")/.." && pwd)"
existing_build="${1:-}"
cmake_extra=()
if [[ -n "$existing_build" && -d "$existing_build/_deps/googletest-src" ]]; then
    cmake_extra+=("-DFETCHCONTENT_SOURCE_DIR_GOOGLETEST=$(cd "$existing_build/_deps/googletest-src" && pwd)")
fi

survivors=0
for patch in "$repo_root"/defects/*.patch; do
    name="$(basename "$patch" .patch)"
    work="$(mktemp -d)"
    echo "=== $name ==="

    git -C "$repo_root" archive HEAD | tar -x -C "$work"
    git -C "$work" apply "$patch" 2>/dev/null || (cd "$work" && patch -p1 --quiet < "$patch")

    cmake -S "$work" -B "$work/build" "${cmake_extra[@]}" > /dev/null
    cmake --build "$work/build" --parallel > /dev/null 2>&1

    if ctest --test-dir "$work/build" > "$work/ctest.log" 2>&1; then
        echo "NOT CAUGHT: all tests passed with this defect"
        survivors=$((survivors + 1))
    else
        echo "caught. Failing tests:"
        grep -E '^\s+[0-9]+ - ' "$work/ctest.log" | sed 's/^\s*/  /'
    fi
    rm -rf "$work"
done

if [[ $survivors -gt 0 ]]; then
    echo "$survivors defect(s) were not caught by the tests"
    exit 1
fi
echo "All planted defects were caught by the test suite."
