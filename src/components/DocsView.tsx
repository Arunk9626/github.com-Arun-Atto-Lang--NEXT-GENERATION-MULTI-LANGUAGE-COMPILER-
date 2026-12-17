export default function DocsView() {
  return (
    <div className="mx-auto max-w-[1000px] space-y-10 px-6 py-10">
      <section className="space-y-2 border-b border-[#232D3F] pb-6">
        <p className="text-xs font-medium text-sky-400">
          Arun-Atto-Lang — NEXT-GENERATION MULTI-LANGUAGE COMPILER ECOSYSTEM
        </p>
        <h1 className="text-3xl font-bold tracking-tight text-slate-50">
          Building Arun-Atto-Lang Locally on Linux & Windows
        </h1>
        <p className="text-sm leading-relaxed text-slate-300">
          Use the <strong className="text-slate-100">Download Repo</strong> action in the top bar to export the complete
          Arun-Atto-Lang C++20 compiler, LLVM backend, runtime modules, interoperability layers, and GitHub Actions
          workflows as a ready-to-build repository.
        </p>
      </section>

      <section className="space-y-3">
        <h2 className="text-lg font-semibold text-slate-100">01. Linux Setup (Ubuntu / Debian)</h2>
        <pre className="overflow-x-auto rounded-lg border border-[#232D3F] bg-[#111827] p-4 font-mono text-xs leading-6 text-slate-200">
{`sudo apt-get update
sudo apt-get install -y build-essential clang llvm llvm-dev cmake ninja-build git python3 nodejs npm rustc cargo

# Configure and build afc with CMake + Ninja
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build

# Optional: enable direct LLVM C++ object emission
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DASTRA_USE_LLVM=ON
cmake --build build`}
        </pre>
      </section>

      <section className="space-y-3">
        <h2 className="text-lg font-semibold text-slate-100">02. Windows Setup (MSVC + LLVM + Ninja)</h2>
        <pre className="overflow-x-auto rounded-lg border border-[#232D3F] bg-[#111827] p-4 font-mono text-xs leading-6 text-slate-200">
{`winget install Kitware.CMake Ninja-build.Ninja LLVM.LLVM Git.Git Python.Python.3.11 OpenJS.NodeJS.LTS Rustlang.Rustup

cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build`}
        </pre>
      </section>

      <section className="space-y-3">
        <h2 className="text-lg font-semibold text-slate-100">03. First Milestone Verification & Expected Output</h2>
        <pre className="overflow-x-auto rounded-lg border border-[#232D3F] bg-[#111827] p-4 font-mono text-xs leading-6 text-slate-200">
{`# Emit LLVM IR (.ll)
./build/afc language/examples/hello.astra --emit-llvm > hello.ll

# Compile LLVM IR directly via clang (on machines with LLVM/Clang installed)
clang hello.ll -o hello
./hello
# Expected output:
# Hello from Arun-Atto-Lang

# Run the automated 4-milestone test suite
bash tests/compiler_tests.sh`}
        </pre>
      </section>

      <section className="space-y-3">
        <h2 className="text-lg font-semibold text-slate-100">04. GitHub Repository Upload</h2>
        <pre className="overflow-x-auto rounded-lg border border-[#232D3F] bg-[#111827] p-4 font-mono text-xs leading-6 text-slate-200">
{`unzip Arun-Atto-Lang-v0.1.0.zip -d Arun-Atto-Lang-repo
cd Arun-Atto-Lang-repo/Arun-Atto-Lang
git init
git add .
git commit -m "feat: initialize Arun-Atto-Lang v0.1 C++20 compiler and monorepo"
git branch -M main
git remote add origin https://github.com/<your-username>/Arun-Atto-Lang.git
git push -u origin main`}
        </pre>
      </section>
    </div>
  );
}
