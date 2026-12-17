"""
Arun-Atto-Lang Multi-Agent Orchestrator
Enforces strict file ownership boundaries across the 5 engineering agents.
"""

from dataclasses import dataclass


@dataclass(frozen=True)
class AgentSpec:
    id: str
    name: str
    branch: str
    owned_paths: tuple[str, ...]
    responsibilities: tuple[str, ...]


AGENT_TEAM: tuple[AgentSpec, ...] = (
    AgentSpec(
        id="architect",
        name="Agent 1: Chief Architect",
        branch="agent/chief-architect",
        owned_paths=("docs/", "CMakeLists.txt", "README.md", "CONTRIBUTING.md"),
        responsibilities=(
            "Maintain master architecture and ADRs",
            "Define module boundaries and ABI contracts",
            "Assign tasks and review cross-agent pull requests",
            "Resolve integration conflicts and approve releases",
        ),
    ),
    AgentSpec(
        id="compiler-agent",
        name="Agent 2: Compiler Engineer",
        branch="agent/compiler-core",
        owned_paths=("compiler/", "llvm-backend/"),
        responsibilities=(
            "Maintain C++20 lexer, parser, AST, and semantic analyzer",
            "Evolve static type system and Astra IR passes",
            "Maintain LLVM IR generator and native target lowering",
        ),
    ),
    AgentSpec(
        id="runtime-agent",
        name="Agent 3: Runtime & Language Engineer",
        branch="agent/runtime-lang",
        owned_paths=("language/", "runtime/", "package-manager/", "interoperability/"),
        responsibilities=(
            "Author Astra formal EBNF grammar and language spec",
            "Maintain C arena allocator, C runtime, and Rust task pool",
            "Maintain Astra Packages CLI and FFI bridges",
        ),
    ),
    AgentSpec(
        id="ide-agent",
        name="Agent 4: IDE & Developer Tools Engineer",
        branch="agent/ide-studio",
        owned_paths=("ide/",),
        responsibilities=(
            "Develop Astra Studio web IDE and diagnostics views",
            "Maintain VS Code TextMate grammar and LSP integration",
            "Build interactive token, AST, and IR inspection tools",
        ),
    ),
    AgentSpec(
        id="qa-agent",
        name="Agent 5: QA, Security & DevOps Engineer",
        branch="agent/qa-devops",
        owned_paths=("tests/", "benchmarks/", "scripts/", ".github/"),
        responsibilities=(
            "Author automated compiler correctness and regression tests",
            "Run security audits on FFI boundaries and package resolution",
            "Maintain CI/CD workflows, benchmarks, and release packaging",
        ),
    ),
)


def validate_ownership(agent_id: str, file_path: str) -> bool:
    for agent in AGENT_TEAM:
        if agent.id == agent_id:
            return any(file_path.startswith(prefix) for prefix in agent.owned_paths)
    return False
