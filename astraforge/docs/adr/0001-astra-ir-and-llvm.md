# ADR 0001: Astra IR and LLVM Backend Separation

## Status
Accepted

## Context
Coupling AST semantic analysis directly to LLVM C++ API calls makes compiler testing brittle and blocks lightweight target backends (like WebAssembly or C++20 bootstrap lowering) when LLVM dev headers are absent.

## Decision
Introduce **Astra IR**, a typed three-address SSA-style intermediate representation (`compiler/codegen/AstraIR.hpp`), between semantic analysis and backend lowering. Optimization passes (`compiler/optimizer/`) operate on Astra IR before emitting LLVM IR (`LLVMIRGen.cpp`) or linking via `llvm-backend/LLVMBackend.cpp`.
