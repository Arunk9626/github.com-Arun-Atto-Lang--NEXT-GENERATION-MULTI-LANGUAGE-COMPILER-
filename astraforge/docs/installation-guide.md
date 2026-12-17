# Arun-Atto-Lang — NEXT-GENERATION MULTI-LANGUAGE COMPILER ECOSYSTEM: Setup Guide

## Linux (Ubuntu / Debian)
```bash
sudo apt-get update
sudo apt-get install -y build-essential clang llvm llvm-dev cmake ninja-build git python3 nodejs npm rustc cargo
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DASTRA_USE_LLVM=ON
cmake --build build
```

## Windows (MSVC + LLVM + Ninja)
```powershell
winget install Kitware.CMake Ninja-build.Ninja LLVM.LLVM Git.Git Python.Python.3.11 OpenJS.NodeJS.LTS Rustlang.Rustup
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

## GitHub Push Commands
```bash
git init
git add .
git commit -m "feat: initialize Arun-Atto-Lang v0.1 compiler and monorepo"
git branch -M main
git remote add origin https://github.com/<your-username>/Arun-Atto-Lang.git
git push -u origin main
```
