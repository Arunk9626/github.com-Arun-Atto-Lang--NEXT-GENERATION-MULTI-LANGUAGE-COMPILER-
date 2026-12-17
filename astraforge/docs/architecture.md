# Arun-Atto-Lang — NEXT-GENERATION MULTI-LANGUAGE COMPILER ECOSYSTEM: Architecture

## 1. Compilation Pipeline
`Source (.astra)` -> `Lexer` -> `Token Stream` -> `Recursive-Descent Parser` -> `AST` -> `Semantic Analyzer & Type Checker` -> `Astra IR` -> `Optimizer (Constant Folding + DCE)` -> `LLVM IR (.ll)` -> `LLVM Backend / C++20 Fallback` -> `Native Executable`.

## 2. Database-Free Local Architecture
- Compiler state, AST, symbol tables, Astra IR, and LLVM IR live entirely in process memory during a single compilation invocation.
- Package manifests (`astra.toml`) and lockfiles (`astra.lock` with SHA-256 integrity hashes) live on disk per project with zero external database dependency.

## 3. Interoperability Boundaries
Astra does not embed foreign language compilers inside `afc`. Instead, `interoperability/` provides explicit ABI bridges:
- **Native Astra Compilation**: `.astra` compiled directly to LLVM IR and native binaries.
- **Foreign-Language Interoperability**: C ABI (`astra_c_ffi.h`), C++20 (`span`/`string_view`), Rust (`#[repr(C)]`), Java (Java 22 FFM `Linker`), Python (`ctypes`), JavaScript/TypeScript (`WebAssembly.instantiate`), C# (`LibraryImport`), and Go (`cgo`).
