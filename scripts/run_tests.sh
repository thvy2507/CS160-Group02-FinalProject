#!/usr/bin/env bash

set -e
set -o pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT"

TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT

CXX="${CXX:-clang++}"

FLAGS=(-std=c++17 -Wall -Wextra -Wpedantic -Werror
       -g -fsanitize=address,undefined
       -fno-omit-frame-pointer -I"$ROOT/include")

mkdir -p "$TMP/obj"

echo "===== COMPILING PROJECT ====="

while IFS= read -r src; do
    obj="$TMP/obj/${src#src/}.o"
    mkdir -p "$(dirname "$obj")"
    "$CXX" "${FLAGS[@]}" -c "$src" -o "$obj"
done < <(find src -name '*.cpp' ! -path 'src/main.cpp')

find "$TMP/obj" -name '*.o' -print0 |
    xargs -0 ar rcs "$TMP/libpfm.a"

passed=0
failed=0

echo "===== REGRESSION TESTS ====="

for test in tests/test_*.cpp; do
    name=$(basename "$test" .cpp)
    mkdir -p "$TMP/$name"

    if "$CXX" "${FLAGS[@]}" "$test" "$TMP/libpfm.a" \
        -o "$TMP/$name/test" &&
        (cd "$TMP/$name" && ./test) > "$TMP/$name.log" 2>&1
    then
        echo "PASS: $name"
        passed=$((passed + 1))
    else
        echo "FAIL: $name"

        if [ -f "$TMP/$name.log" ]; then
            cat "$TMP/$name.log"
        fi

        failed=$((failed + 1))
    fi
done

echo ""
echo "===== SUMMARY ====="
echo "Passed: $passed"
echo "Failed: $failed"
echo "Total:  $((passed + failed))"

[ "$failed" -eq 0 ]