import { AgentProfile } from '../types/astra';

export interface AstraExample {
  id: string;
  filename: string;
  title: string;
  description: string;
  code: string;
}

export const ASTRA_EXAMPLES: AstraExample[] = [
  {
    id: 'hello',
    filename: 'hello.astra',
    title: 'Hello World Milestone',
    description: 'First compiler milestone printing a string literal and returning exit code 0.',
    code: `fn main() -> int {
    let message: string = "Hello from Arun-Atto-Lang";
    print(message);
    return 0;
}`,
  },
  {
    id: 'functions',
    filename: 'functions.astra',
    title: 'Functions & Type Inference',
    description: 'Demonstrates function calls and inferred local variable typing (let result = ...).',
    code: `fn add(a: int, b: int) -> int {
    return a + b;
}

fn main() -> int {
    let result = add(10, 20);
    print(result);
    return 0;
}`,
  },
  {
    id: 'fibonacci',
    filename: 'fibonacci.astra',
    title: 'Recursion & Control Flow',
    description: 'Recursive Fibonacci sequence with if/else branching and while loop iteration.',
    code: `fn fib(n: int) -> int {
    if n <= 1 {
        return n;
    }
    return fib(n - 1) + fib(n - 2);
}

fn main() -> int {
    let i: int = 0;
    while i < 8 {
        print(fib(i));
        i = i + 1;
    }
    return 0;
}`,
  },
  {
    id: 'structs',
    filename: 'structs_and_consts.astra',
    title: 'Structs & Constant Folding',
    description: 'User-defined struct types, immutable constants, and compile-time IR optimization.',
    code: `struct Vector2 {
    x: int,
    y: int
}

fn dot(a: Vector2, b: Vector2) -> int {
    return a.x * b.x + a.y * b.y;
}

fn main() -> int {
    const scale: int = 2;
    let v1 = Vector2 { x: 3 * scale, y: 4 * scale };
    let v2 = Vector2 { x: 5, y: 10 };
    let d = dot(v1, v2);
    print("Dot product:");
    print(d);
    return 0;
}`,
  },
];

export const AGENT_PROFILES: AgentProfile[] = [
  {
    id: 'architect',
    number: '01',
    title: 'Chief Architect',
    branch: 'agent/chief-architect',
    ownedPaths: ['docs/', 'CMakeLists.txt', 'README.md', 'CONTRIBUTING.md'],
    primaryTech: 'Architecture · ADRs · CMake',
    responsibilities: [
      'Maintain master system architecture and Architecture Decision Records',
      'Define module interfaces and ABI contracts between compiler and runtime',
      'Assign scoped tasks and approve pull requests across Agents 2–5',
      'Resolve integration conflicts and enforce feature-completeness honesty',
    ],
  },
  {
    id: 'compiler-agent',
    number: '02',
    title: 'Compiler Engineer',
    branch: 'agent/compiler-core',
    ownedPaths: ['compiler/', 'llvm-backend/'],
    primaryTech: 'C++20 · Astra IR · LLVM',
    responsibilities: [
      'Implement lexer, recursive-descent parser, and typed AST nodes',
      'Enforce semantic analysis, lexical scoping, and static type inference',
      'Develop Astra IR and constant folding / dead code elimination passes',
      'Emit valid LLVM IR (.ll) and maintain x86-64 / ARM64 backend lowering',
    ],
  },
  {
    id: 'runtime-agent',
    number: '03',
    title: 'Runtime & Language Engineer',
    branch: 'agent/runtime-lang',
    ownedPaths: ['language/', 'runtime/', 'package-manager/', 'interoperability/'],
    primaryTech: 'C · Rust · Python · FFI',
    responsibilities: [
      'Author formal Astra EBNF grammar and language specification',
      'Build C arena memory allocator, runtime ABI, and Rust task pool',
      'Maintain Astra Packages CLI (astra_pkg.py) and SHA-256 lockfiles',
      'Implement C, C++, Rust, JVM, Python, Wasm, .NET, and Go ABI bridges',
    ],
  },
  {
    id: 'ide-agent',
    number: '04',
    title: 'IDE & Developer Tools Engineer',
    branch: 'agent/ide-studio',
    ownedPaths: ['ide/'],
    primaryTech: 'TypeScript · React · VS Code',
    responsibilities: [
      'Build Astra Studio web IDE decoupled from the compiler binary',
      'Maintain VS Code TextMate syntax highlighting grammar',
      'Surface token tables, AST explorers, Astra IR diffs, and LLVM IR views',
      'Design LSP and debugger protocol integration plans',
    ],
  },
  {
    id: 'qa-agent',
    number: '05',
    title: 'QA, Security & DevOps Engineer',
    branch: 'agent/qa-devops',
    ownedPaths: ['tests/', 'benchmarks/', 'scripts/', '.github/'],
    primaryTech: 'Shell · GitHub Actions · Security',
    responsibilities: [
      'Maintain automated compiler correctness and regression test suites',
      'Audit FFI boundaries, path confinement, and package integrity checks',
      'Maintain CMake + Ninja CI workflows for Linux and Windows targets',
      'Verify reproducible builds and release packaging before merges',
    ],
  },
];

export const PIPELINE_STAGES = [
  { step: '01', name: 'Source Code', detail: '.astra UTF-8 text input' },
  { step: '02', name: 'Lexer', detail: 'Tokenization & escape decoding' },
  { step: '03', name: 'Parser', detail: 'Recursive-descent AST construction' },
  { step: '04', name: 'Semantic & Types', detail: 'Scope checks & type inference' },
  { step: '05', name: 'Astra IR', detail: 'Three-address SSA-style IR' },
  { step: '06', name: 'Optimizer', detail: 'Constant folding & DCE passes' },
  { step: '07', name: 'LLVM IR', detail: 'Typed LLVM .ll module emission' },
  { step: '08', name: 'Native Binary', detail: 'LLVM / C++20 machine code' },
];

export const INTEROP_MATRIX = [
  {
    ecosystem: 'C & C++20',
    category: 'Foreign-Language Interoperability',
    mechanism: 'C ABI header (astra_c_ffi.h) + C++20 std::span / string_view bridge',
    modulePath: 'interoperability/c/ · interoperability/cpp/',
    status: 'ABI Bridge Implemented',
  },
  {
    ecosystem: 'Rust',
    category: 'Cross-Language Linking',
    mechanism: '#[repr(C)] zero-copy slice validation & FFI staticlib exports',
    modulePath: 'interoperability/rust/lib.rs · runtime/threading/task_pool.rs',
    status: 'ABI Bridge Implemented',
  },
  {
    ecosystem: 'Java (JVM)',
    category: 'Foreign-Language Interoperability',
    mechanism: 'Java 22+ Foreign Function & Memory (FFM) Linker downcall handles',
    modulePath: 'interoperability/java/AstraBridge.java',
    status: 'FFM Bridge Implemented',
  },
  {
    ecosystem: 'Python',
    category: 'Foreign-Language Interoperability',
    mechanism: 'ctypes CDLL loader calling exported Astra C ABI symbols',
    modulePath: 'interoperability/python/astra_py_ext.py',
    status: 'ctypes Wrapper Implemented',
  },
  {
    ecosystem: 'JavaScript / TypeScript',
    category: 'WebAssembly Target & Host Bridge',
    mechanism: 'WebAssembly.instantiate host imports for wasm32 Astra builds',
    modulePath: 'interoperability/javascript/astra_wasm_bridge.ts',
    status: 'Host Bridge Implemented',
  },
  {
    ecosystem: 'C# (.NET)',
    category: 'Foreign-Language Interoperability',
    mechanism: '.NET [LibraryImport] P/Invoke bindings over C ABI slices',
    modulePath: 'interoperability/dotnet/AstraInterop.cs',
    status: 'P/Invoke Bridge Implemented',
  },
  {
    ecosystem: 'Go',
    category: 'Foreign-Language Interoperability',
    mechanism: 'cgo struct pinning for synchronous C ABI library calls',
    modulePath: 'interoperability/go/astra_bridge.go',
    status: 'cgo Bridge Implemented',
  },
];

export const FEATURE_STATUS_TABLE = [
  { feature: 'Functions (fn), parameters, return types', state: 'Implemented (v0.1)', notes: 'Verified in afc compiler & tests' },
  { feature: 'Variables (let), constants (const), type inference', state: 'Implemented (v0.1)', notes: 'Explicit & inferred static typing' },
  { feature: 'Primitive types (int, float, bool, string, void)', state: 'Implemented (v0.1)', notes: '64-bit i64, IEEE f64, i1, C-string' },
  { feature: 'Structs & field access / initialization', state: 'Implemented (v0.1)', notes: 'Named fields & dot access' },
  { feature: 'Control flow (if / else, while, return)', state: 'Implemented (v0.1)', notes: 'Return-path verification enforced' },
  { feature: 'Astra IR + Constant Folding + DCE Optimizer', state: 'Implemented (v0.1)', notes: 'Live IR diff visible in Studio' },
  { feature: 'LLVM IR (.ll) emitter (x86-64 & ARM64)', state: 'Implemented (v0.1)', notes: 'Native linking via LLVM or C++20' },
  { feature: 'Modules, traits/interfaces, generics, enums', state: 'Planned (Phase 3)', notes: 'Documented in spec; not yet in afc' },
  { feature: 'Pattern matching, async/await, direct foreign frontends', state: 'Planned (Phase 3–4)', notes: 'Scheduled after core stabilization' },
];
