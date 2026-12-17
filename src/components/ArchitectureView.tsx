import { useState } from 'react';
import { ArrowRight, CheckCircle2, Play, XCircle } from 'lucide-react';
import { FEATURE_STATUS_TABLE, INTEROP_MATRIX, PIPELINE_STAGES } from '../data/ecosystemData';

export default function ArchitectureView() {
  const [testRunning, setTestRunning] = useState(false);
  const [testResult, setTestResult] = useState<{ passed: boolean; output: string; stderr: string } | null>(null);

  const handleRunTests = async () => {
    setTestRunning(true);
    try {
      const res = await fetch('/api/tests/run', { method: 'POST' });
      const data = await res.json();
      setTestResult(data);
    } catch (err) {
      setTestResult({
        passed: false,
        output: '',
        stderr: err instanceof Error ? err.message : 'Failed to run tests',
      });
    } finally {
      setTestRunning(false);
    }
  };

  return (
    <div className="mx-auto max-w-[1200px] space-y-12 px-6 py-10">
      {/* Header */}
      <section className="space-y-3 border-b border-[#232D3F] pb-8">
        <p className="text-xs font-medium text-sky-400">Arun-Atto-Lang — NEXT-GENERATION MULTI-LANGUAGE COMPILER ECOSYSTEM</p>
        <h1 className="text-3xl font-bold tracking-tight text-slate-50">
          Database-Free C++20 Compiler Pipeline & LLVM Backend
        </h1>
        <p className="max-w-3xl text-[15px] leading-relaxed text-slate-300">
          Arun-Atto-Lang compiles original Astra source files through an in-memory C++20 frontend, emits typed
          three-address Astra IR for constant folding and dead-code elimination, lowers to LLVM IR (.ll), and produces
          native machine executables without any external database dependency.
        </p>
      </section>

      {/* 01. Compilation Pipeline */}
      <section className="space-y-5">
        <div>
          <h2 className="text-xl font-semibold text-slate-100">01. Compilation Pipeline</h2>
          <p className="mt-1 text-sm text-slate-400">
            Every stage is implemented in <code className="font-mono text-slate-300">astraforge/compiler/</code> and
            inspectable live inside Studio IDE.
          </p>
        </div>

        <div className="grid grid-cols-1 gap-3 sm:grid-cols-2 lg:grid-cols-4">
          {PIPELINE_STAGES.map((stage, idx) => (
            <div
              key={stage.step}
              className="flex flex-col justify-between rounded-lg border border-[#232D3F] bg-[#111827] p-4"
            >
              <div className="flex items-center justify-between">
                <span className="font-mono text-xs text-sky-400 tabular-nums">{stage.step}</span>
                {idx < PIPELINE_STAGES.length - 1 && <ArrowRight className="h-3.5 w-3.5 text-slate-600" />}
              </div>
              <div className="mt-3">
                <div className="text-sm font-semibold text-slate-100">{stage.name}</div>
                <div className="mt-1 text-xs text-slate-400">{stage.detail}</div>
              </div>
            </div>
          ))}
        </div>
      </section>

      {/* 02. Live Automated Compiler Test Runner */}
      <section className="rounded-lg border border-[#232D3F] bg-[#111827] p-6">
        <div className="flex flex-wrap items-center justify-between gap-4">
          <div>
            <h2 className="text-lg font-semibold text-slate-100">02. Automated Compiler Verification</h2>
            <p className="mt-1 text-sm text-slate-400">
              Executes <code className="font-mono text-slate-300">tests/compiler_tests.sh</code> against the compiled
              C++20 <code className="font-mono text-slate-300">afc</code> binary on this server.
            </p>
          </div>
          <button
            type="button"
            disabled={testRunning}
            onClick={handleRunTests}
            className="flex items-center gap-2 rounded-md bg-sky-500 px-4 py-2 text-xs font-semibold text-slate-950 hover:bg-sky-400 disabled:opacity-50 whitespace-nowrap shrink-0 cursor-pointer"
          >
            <Play className="h-3.5 w-3.5 fill-current" />
            <span>{testRunning ? 'Running Suite...' : 'Run Compiler Tests'}</span>
          </button>
        </div>

        {testResult && (
          <div className="mt-4 rounded-md border border-[#232D3F] bg-[#0B0F17] p-4">
            <div className="mb-2 flex items-center gap-2 text-xs font-semibold">
              {testResult.passed ? (
                <>
                  <CheckCircle2 className="h-4 w-4 text-emerald-400" />
                  <span className="text-emerald-300">All Milestone Tests Passed</span>
                </>
              ) : (
                <>
                  <XCircle className="h-4 w-4 text-red-400" />
                  <span className="text-red-300">Test Run Failed</span>
                </>
              )}
            </div>
            <pre className="overflow-x-auto font-mono text-xs leading-6 text-slate-200 whitespace-pre-wrap">
              {testResult.output || testResult.stderr}
            </pre>
          </div>
        )}
      </section>

      {/* 03. Language Feature Matrix */}
      <section className="space-y-4">
        <div>
          <h2 className="text-xl font-semibold text-slate-100">03. Astra Language Specification Status</h2>
          <p className="mt-1 text-sm text-slate-400">
            Implemented v0.1 compiler capabilities are strictly separated from Phase 3–4 roadmap features.
          </p>
        </div>

        <div className="overflow-x-auto rounded-lg border border-[#232D3F] bg-[#111827]">
          <table className="w-full text-left text-sm">
            <thead className="border-b border-[#232D3F] bg-[#0E1420] text-xs text-slate-400">
              <tr>
                <th className="px-4 py-3 font-medium">Language Capability</th>
                <th className="px-4 py-3 font-medium">Status</th>
                <th className="px-4 py-3 font-medium">Engineering Notes</th>
              </tr>
            </thead>
            <tbody className="divide-y divide-[#1E293B] text-xs">
              {FEATURE_STATUS_TABLE.map((row) => (
                <tr key={row.feature} className="hover:bg-slate-800/30">
                  <td className="px-4 py-3 font-medium text-slate-200">{row.feature}</td>
                  <td
                    className={`px-4 py-3 font-mono ${
                      row.state.startsWith('Implemented') ? 'text-emerald-400' : 'text-amber-400'
                    }`}
                  >
                    {row.state}
                  </td>
                  <td className="px-4 py-3 text-slate-400">{row.notes}</td>
                </tr>
              ))}
            </tbody>
          </table>
        </div>
      </section>

      {/* 04. Multi-Language Interoperability Architecture */}
      <section className="space-y-4">
        <div>
          <h2 className="text-xl font-semibold text-slate-100">04. Multi-Language Interoperability Boundaries</h2>
          <p className="mt-1 text-sm text-slate-400">
            Astra does not claim to compile foreign source languages directly. Each external ecosystem integrates via an
            explicit ABI or WebAssembly bridge in <code className="font-mono text-slate-300">interoperability/</code>.
          </p>
        </div>

        <div className="overflow-x-auto rounded-lg border border-[#232D3F] bg-[#111827]">
          <table className="w-full text-left text-sm">
            <thead className="border-b border-[#232D3F] bg-[#0E1420] text-xs text-slate-400">
              <tr>
                <th className="px-4 py-3 font-medium">Ecosystem</th>
                <th className="px-4 py-3 font-medium">Integration Category</th>
                <th className="px-4 py-3 font-medium">Mechanism</th>
                <th className="px-4 py-3 font-medium">Module Path</th>
              </tr>
            </thead>
            <tbody className="divide-y divide-[#1E293B] text-xs">
              {INTEROP_MATRIX.map((row) => (
                <tr key={row.ecosystem} className="hover:bg-slate-800/30">
                  <td className="px-4 py-3 font-semibold text-slate-100">{row.ecosystem}</td>
                  <td className="px-4 py-3 text-slate-300">{row.category}</td>
                  <td className="px-4 py-3 text-slate-400">{row.mechanism}</td>
                  <td className="px-4 py-3 font-mono text-sky-400">{row.modulePath}</td>
                </tr>
              ))}
            </tbody>
          </table>
        </div>
      </section>
    </div>
  );
}
