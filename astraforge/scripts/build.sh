#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="$ROOT_DIR/build"
mkdir -p "$BUILD_DIR"

echo "[Arun-Atto-Lang] Building C++20 compiler (afc)..."
g++ -std=c++20 -O2 -Wall -Wextra \
  "$ROOT_DIR/compiler/main.cpp" \
  "$ROOT_DIR/compiler/lexer/Lexer.cpp" \
  "$ROOT_DIR/compiler/parser/Parser.cpp" \
  "$ROOT_DIR/compiler/semantic/SemanticAnalyzer.cpp" \
  "$ROOT_DIR/compiler/codegen/AstraIRGen.cpp" \
  "$ROOT_DIR/compiler/optimizer/Optimizer.cpp" \
  "$ROOT_DIR/compiler/codegen/LLVMIRGen.cpp" \
  "$ROOT_DIR/compiler/codegen/CppBackend.cpp" \
  -o "$BUILD_DIR/afc"

echo "[Arun-Atto-Lang] Built $BUILD_DIR/afc"
