# Contributing to Arun-Atto-Lang

## Five-Agent Branch & Module Ownership
1. `agent/chief-architect` — `docs/`, `CMakeLists.txt`, `README.md`, `CONTRIBUTING.md`
2. `agent/compiler-core` — `compiler/`, `llvm-backend/`
3. `agent/runtime-lang` — `language/`, `runtime/`, `package-manager/`, `interoperability/`
4. `agent/ide-studio` — `ide/`
5. `agent/qa-devops` — `tests/`, `benchmarks/`, `scripts/`, `.github/`

Never merge changes without passing `bash tests/compiler_tests.sh` and Agent 1 architectural review.
