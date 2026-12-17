#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
AFC="$ROOT_DIR/build/afc"

if [ ! -x "$AFC" ]; then
  bash "$ROOT_DIR/scripts/build.sh"
fi

TMP_DIR="$(mktemp -d)"
trap 'rm -rf "$TMP_DIR"' EXIT

echo "[Test 1] hello.astra"
"$AFC" "$ROOT_DIR/language/examples/hello.astra" --emit-llvm > "$TMP_DIR/hello.ll"
"$AFC" "$ROOT_DIR/language/examples/hello.astra" --emit-cpp > "$TMP_DIR/hello.cpp"
g++ -std=c++20 -O2 "$TMP_DIR/hello.cpp" -o "$TMP_DIR/hello_bin"
OUT1="$("$TMP_DIR/hello_bin")"
[ "$OUT1" = "Hello from Arun-Atto-Lang" ]
echo "PASS hello.astra -> $OUT1"

echo "[Test 2] functions.astra"
"$AFC" "$ROOT_DIR/language/examples/functions.astra" --emit-cpp > "$TMP_DIR/functions.cpp"
g++ -std=c++20 -O2 "$TMP_DIR/functions.cpp" -o "$TMP_DIR/functions_bin"
OUT2="$("$TMP_DIR/functions_bin")"
[ "$OUT2" = "30" ]
echo "PASS functions.astra -> $OUT2"

echo "[Test 3] fibonacci.astra"
"$AFC" "$ROOT_DIR/language/examples/fibonacci.astra" --emit-cpp > "$TMP_DIR/fib.cpp"
g++ -std=c++20 -O2 "$TMP_DIR/fib.cpp" -o "$TMP_DIR/fib_bin"
OUT3="$("$TMP_DIR/fib_bin" | tr '\n' ' ' | sed 's/ $//')"
[ "$OUT3" = "0 1 1 2 3 5 8 13" ]
echo "PASS fibonacci.astra -> $OUT3"

echo "[Test 4] structs_and_consts.astra"
"$AFC" "$ROOT_DIR/language/examples/structs_and_consts.astra" --emit-cpp > "$TMP_DIR/structs.cpp"
g++ -std=c++20 -O2 "$TMP_DIR/structs.cpp" -o "$TMP_DIR/structs_bin"
OUT4="$("$TMP_DIR/structs_bin" | tr '\n' ' ' | sed 's/ $//')"
[ "$OUT4" = "Dot product: 110" ]
echo "PASS structs_and_consts.astra -> $OUT4"

echo "All 4 Arun-Atto-Lang compiler milestone tests passed."
