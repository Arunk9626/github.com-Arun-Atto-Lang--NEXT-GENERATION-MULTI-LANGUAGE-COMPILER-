# Arun-Atto-Lang — NEXT-GENERATION MULTI-LANGUAGE COMPILER ECOSYSTEM

**One Compiler. Multiple Languages. Infinite Possibilities.**

Arun-Atto-Lang is an independent, modular programming language and compiler ecosystem centered on the **Astra** language, the **Arun-Atto-Lang Compiler (`afc`)** written in C++20, **Astra IR**, an **LLVM** native backend, **Astra Packages**, **Astra Studio**, and a five-agent engineering workflow.

## Core Components

- `compiler/` — C++20 compiler frontend & middle-end (lexer, recursive-descent parser, AST, semantic analyzer, static type checker, Astra IR, optimizer, LLVM IR generator).
- `llvm-backend/` — Native LLVM C++ API integration for x86-64 and ARM64 machine code generation.
- `language/` — Formal Astra EBNF grammar, specification, standard library, and runnable `.astra` examples.
- `runtime/` — C arena allocator (`arena.c`), C runtime (`astra_rt.c`), and Rust work-stealing task pool (`task_pool.rs`).
- `interoperability/` — Explicit foreign-language ABI bridges (C, C++, Rust, Java/JVM, Python C API, JavaScript/Wasm, C#/.NET, Go).
- `package-manager/` — `astra` CLI (`astra new`, `build`, `run`, `test`, `add`, `remove`, `update`, `clean`, `doctor`).
- `agents/` — Five specialized AI engineering agents with strict directory ownership.
- `ide/` — Astra Studio web workspace and VS Code TextMate grammar extension.

## Quick Build (C++20 + CMake + Ninja)

```bash
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/afc language/examples/hello.astra --emit-llvm
```

See `docs/installation-guide.md` for Windows and Linux toolchain setup.
