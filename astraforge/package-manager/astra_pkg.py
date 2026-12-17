#!/usr/bin/env python3
"""
Astra Packages CLI (astra) v0.1.0
Local, reproducible package manager and workspace runner for Arun-Atto-Lang.
"""

import argparse
import hashlib
import json
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path

ASTRA_PKG_VERSION = "0.1.0"

BUILTIN_REGISTRY = {
    "std/math": {"version": "0.1.2", "description": "Integer and floating-point math utilities"},
    "std/io": {"version": "0.1.0", "description": "Buffered console and file I/O primitives"},
    "std/collections": {"version": "0.1.1", "description": "Vector, RingBuffer, and HashMap containers"},
    "interop/c": {"version": "0.1.0", "description": "C ABI slice and pointer wrappers"},
    "interop/rust": {"version": "0.1.0", "description": "Safe FFI bridge for Rust static libraries"},
    "net/http": {"version": "0.1.0", "description": "HTTP/1.1 client and router primitives"},
}


def validate_name(name: str) -> str:
    if not re.fullmatch(r"[a-zA-Z0-9_-]{1,64}", name):
        raise ValueError(f"Invalid project name '{name}'. Use alphanumeric characters, '-' or '_'.")
    return name


def write_lockfile(project_dir: Path, deps: dict[str, str]) -> None:
    lock_entries = []
    for pkg, ver in sorted(deps.items()):
        digest = hashlib.sha256(f"{pkg}@{ver}".encode("utf-8")).hexdigest()
        lock_entries.append({"name": pkg, "version": ver, "integrity": f"sha256-{digest}"})
    (project_dir / "astra.lock").write_text(json.dumps({"lockfileVersion": 1, "packages": lock_entries}, indent=2) + "\n")


def load_manifest(project_dir: Path) -> tuple[dict, dict[str, str]]:
    manifest = project_dir / "astra.toml"
    if not manifest.exists():
        raise FileNotFoundError(f"No astra.toml found in {project_dir}")
    meta = {"name": project_dir.name, "version": "0.1.0", "entry": "src/main.astra"}
    deps: dict[str, str] = {}
    section = ""
    for raw in manifest.read_text().splitlines():
        line = raw.strip()
        if not line or line.startswith("#"):
            continue
        if line.startswith("[") and line.endswith("]"):
            section = line[1:-1].strip()
            continue
        if "=" in line:
            k, v = [p.strip() for p in line.split("=", 1)]
            v = v.strip('"').strip("'")
            if section == "package":
                meta[k] = v
            elif section == "dependencies":
                deps[k] = v
    return meta, deps


def save_manifest(project_dir: Path, meta: dict, deps: dict[str, str]) -> None:
    lines = [
        "[package]",
        f'name = "{meta.get("name", "app")}"',
        f'version = "{meta.get("version", "0.1.0")}"',
        f'entry = "{meta.get("entry", "src/main.astra")}"',
        "",
        "[dependencies]",
    ]
    for pkg, ver in sorted(deps.items()):
        lines.append(f'"{pkg}" = "{ver}"')
    (project_dir / "astra.toml").write_text("\n".join(lines) + "\n")


def cmd_new(args: argparse.Namespace) -> int:
    name = validate_name(args.name)
    root = Path(args.workdir).resolve() / name
    if root.exists():
        print(f"error: directory '{root}' already exists", file=sys.stderr)
        return 1
    (root / "src").mkdir(parents=True)
    (root / "tests").mkdir(parents=True)
    save_manifest(root, {"name": name, "version": "0.1.0", "entry": "src/main.astra"}, {})
    write_lockfile(root, {})
    (root / "src" / "main.astra").write_text(
        f'fn main() -> int {{\n    print("Hello from {name}");\n    return 0;\n}}\n'
    )
    print(f"Created Astra package '{name}' at {root}")
    return 0


def cmd_add(args: argparse.Namespace) -> int:
    root = Path(args.workdir).resolve()
    meta, deps = load_manifest(root)
    pkg = args.package
    if pkg not in BUILTIN_REGISTRY:
        print(f"error: package '{pkg}' not found in local Astra registry", file=sys.stderr)
        return 1
    ver = f"^{BUILTIN_REGISTRY[pkg]['version']}"
    deps[pkg] = ver
    save_manifest(root, meta, deps)
    write_lockfile(root, deps)
    print(f"Added {pkg} ({ver}) and updated astra.lock")
    return 0


def cmd_remove(args: argparse.Namespace) -> int:
    root = Path(args.workdir).resolve()
    meta, deps = load_manifest(root)
    if args.package not in deps:
        print(f"error: package '{args.package}' is not installed", file=sys.stderr)
        return 1
    del deps[args.package]
    save_manifest(root, meta, deps)
    write_lockfile(root, deps)
    print(f"Removed {args.package} and updated astra.lock")
    return 0


def cmd_update(args: argparse.Namespace) -> int:
    root = Path(args.workdir).resolve()
    meta, deps = load_manifest(root)
    for pkg in list(deps.keys()):
        if pkg in BUILTIN_REGISTRY:
            deps[pkg] = f"^{BUILTIN_REGISTRY[pkg]['version']}"
    save_manifest(root, meta, deps)
    write_lockfile(root, deps)
    print(f"Updated {len(deps)} dependency lock entries in astra.lock")
    return 0


def cmd_clean(args: argparse.Namespace) -> int:
    root = Path(args.workdir).resolve()
    target = root / "target"
    if target.exists():
        shutil.rmtree(target)
        print(f"Removed {target}")
    else:
        print("Clean: no build artifacts found")
    return 0


def cmd_doctor(_args: argparse.Namespace) -> int:
    checks = {
        "g++": shutil.which("g++"),
        "clang++": shutil.which("clang++"),
        "cmake": shutil.which("cmake"),
        "ninja": shutil.which("ninja"),
        "llvm-config": shutil.which("llvm-config"),
        "python3": shutil.which("python3"),
        "node": shutil.which("node"),
        "rustc": shutil.which("rustc"),
    }
    print("Arun-Atto-Lang Environment Doctor")
    print("-" * 40)
    for tool, path in checks.items():
        status = path if path else "not installed"
        print(f"{tool:<14} {status}")
    return 0


def find_afc() -> str | None:
    repo_afc = Path(__file__).resolve().parent.parent / "build" / "afc"
    if repo_afc.exists():
        return str(repo_afc)
    return shutil.which("afc")


def cmd_build(args: argparse.Namespace) -> int:
    root = Path(args.workdir).resolve()
    meta, _ = load_manifest(root)
    entry = root / meta.get("entry", "src/main.astra")
    afc = find_afc()
    if not afc:
        print("error: 'afc' compiler binary not built yet", file=sys.stderr)
        return 1
    out_dir = root / "target"
    out_dir.mkdir(exist_ok=True)
    ll_res = subprocess.run([afc, str(entry), "--emit-llvm"], capture_output=True, text=True)
    if ll_res.returncode != 0:
        print(ll_res.stderr, file=sys.stderr)
        return ll_res.returncode
    (out_dir / f"{meta['name']}.ll").write_text(ll_res.stdout)

    cpp_res = subprocess.run([afc, str(entry), "--emit-cpp"], capture_output=True, text=True)
    cpp_file = out_dir / f"{meta['name']}.cpp"
    bin_file = out_dir / meta["name"]
    cpp_file.write_text(cpp_res.stdout)
    gpp = shutil.which("g++")
    if gpp:
        subprocess.run([gpp, "-std=c++20", "-O2", str(cpp_file), "-o", str(bin_file)], check=True)
    print(f"Built {meta['name']} -> {bin_file} (+ LLVM IR {meta['name']}.ll)")
    return 0


def cmd_run(args: argparse.Namespace) -> int:
    rc = cmd_build(args)
    if rc != 0:
        return rc
    root = Path(args.workdir).resolve()
    meta, _ = load_manifest(root)
    bin_file = root / "target" / meta["name"]
    run_res = subprocess.run([str(bin_file)], capture_output=True, text=True)
    if run_res.stdout:
        print(run_res.stdout, end="")
    if run_res.stderr:
        print(run_res.stderr, file=sys.stderr, end="")
    return run_res.returncode


def cmd_test(args: argparse.Namespace) -> int:
    root = Path(args.workdir).resolve()
    afc = find_afc()
    if not afc:
        print("error: 'afc' compiler binary not found", file=sys.stderr)
        return 1
    test_files = list((root / "tests").glob("*.astra")) if (root / "tests").exists() else []
    if not test_files:
        print("0 Astra test files found in tests/; running entry build verification.")
        return cmd_build(args)
    for tf in test_files:
        res = subprocess.run([afc, str(tf), "--emit-llvm"], capture_output=True, text=True)
        if res.returncode != 0:
            print(f"FAIL {tf.name}: {res.stderr}")
            return 1
        print(f"PASS {tf.name}")
    return 0


def main() -> int:
    parser = argparse.ArgumentParser(prog="astra", description="Astra Packages CLI")
    parser.add_argument("--version", action="version", version=f"astra {ASTRA_PKG_VERSION}")
    parser.add_argument("--workdir", default=".", help="Workspace directory")
    sub = parser.add_subparsers(dest="command")

    p_new = sub.add_parser("new", help="Create a new Astra package")
    p_new.add_argument("name")

    sub.add_parser("build", help="Compile the current Astra package")
    sub.add_parser("run", help="Compile and execute the current Astra package")
    sub.add_parser("test", help="Run Astra package tests")

    p_add = sub.add_parser("add", help="Add a dependency")
    p_add.add_argument("package")

    p_rm = sub.add_parser("remove", help="Remove a dependency")
    p_rm.add_argument("package")

    sub.add_parser("update", help="Update dependencies and lockfile")
    sub.add_parser("clean", help="Clean target build artifacts")
    sub.add_parser("doctor", help="Check local compiler toolchain")

    args = parser.parse_args()
    dispatch = {
        "new": cmd_new,
        "build": cmd_build,
        "run": cmd_run,
        "test": cmd_test,
        "add": cmd_add,
        "remove": cmd_remove,
        "update": cmd_update,
        "clean": cmd_clean,
        "doctor": cmd_doctor,
    }
    if args.command not in dispatch:
        parser.print_help()
        return 0
    return dispatch[args.command](args)


if __name__ == "__main__":
    raise SystemExit(main())
