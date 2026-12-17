import { useEffect, useState } from 'react';
import { Package, Terminal } from 'lucide-react';

const AVAILABLE_PACKAGES = [
  'std/math',
  'std/io',
  'std/collections',
  'interop/c',
  'interop/rust',
  'net/http',
];

const CLI_ACTIONS: Array<{ label: string; cmd: string; arg?: string }> = [
  { label: 'astra new myproject', cmd: 'new', arg: 'myproject' },
  { label: 'astra build', cmd: 'build' },
  { label: 'astra run', cmd: 'run' },
  { label: 'astra test', cmd: 'test' },
  { label: 'astra update', cmd: 'update' },
  { label: 'astra clean', cmd: 'clean' },
  { label: 'astra doctor', cmd: 'doctor' },
  { label: 'astra --version', cmd: 'version' },
];

export default function PackagesView() {
  const [selectedPkg, setSelectedPkg] = useState('std/math');
  const [running, setRunning] = useState(false);
  const [terminalLog, setTerminalLog] = useState<string>('');
  const [manifest, setManifest] = useState<string>('');
  const [lockfile, setLockfile] = useState<string>('');

  const runPkgCommand = async (command: string, arg?: string) => {
    setRunning(true);
    try {
      const res = await fetch('/api/pkg', {
        method: 'POST',
        headers: { 'Content-Type': 'application/json' },
        body: JSON.stringify({ command, arg }),
      });
      const data = await res.json();
      const cmdLabel = command === 'version' ? 'astra --version' : `astra ${command}${arg ? ` ${arg}` : ''}`;
      const output = [data.stdout, data.stderr, data.error].filter(Boolean).join('\n').trim() || '(done)';
      setTerminalLog((prev) => `${prev ? prev + '\n\n' : ''}$ ${cmdLabel}\n${output}`);
      if (typeof data.manifest === 'string') setManifest(data.manifest);
      if (typeof data.lockfile === 'string') setLockfile(data.lockfile);
    } catch (err) {
      setTerminalLog((prev) => `${prev}\nerror: ${err instanceof Error ? err.message : 'Request failed'}`);
    } finally {
      setRunning(false);
    }
  };

  useEffect(() => {
    void runPkgCommand('doctor');
  }, []);

  return (
    <div className="mx-auto max-w-[1200px] space-y-8 px-6 py-10">
      <section className="space-y-2 border-b border-[#232D3F] pb-6">
        <p className="text-xs font-medium text-sky-400">Astra Packages CLI</p>
        <h1 className="text-3xl font-bold tracking-tight text-slate-50">
          Reproducible Package Management & Integrity Lockfiles
        </h1>
        <p className="max-w-3xl text-sm leading-relaxed text-slate-300">
          Every button below executes the real Python <code className="font-mono text-slate-200">astra_pkg.py</code>{' '}
          CLI inside an isolated project workspace, generating <code className="font-mono text-slate-200">astra.toml</code>{' '}
          manifests and SHA-256 verified <code className="font-mono text-slate-200">astra.lock</code> lockfiles.
        </p>
      </section>

      {/* Command Controls */}
      <section className="space-y-4 rounded-lg border border-[#232D3F] bg-[#111827] p-5">
        <div className="flex flex-wrap items-center gap-2">
          {CLI_ACTIONS.map((act) => (
            <button
              key={act.label}
              type="button"
              disabled={running}
              onClick={() => void runPkgCommand(act.cmd, act.arg)}
              className="rounded-md border border-[#232D3F] bg-[#161E2E] px-3 py-2 font-mono text-xs text-slate-200 hover:border-sky-500/50 hover:text-white disabled:opacity-50 whitespace-nowrap shrink-0 cursor-pointer"
            >
              {act.label}
            </button>
          ))}
        </div>

        <div className="flex flex-wrap items-center gap-3 border-t border-[#232D3F] pt-4">
          <div className="flex items-center gap-2 text-xs text-slate-300">
            <Package className="h-4 w-4 text-slate-400" />
            <span>Dependency:</span>
          </div>
          <select
            aria-label="Select Astra package"
            value={selectedPkg}
            onChange={(e) => setSelectedPkg(e.target.value)}
            className="h-9 rounded-md border border-[#232D3F] bg-[#0B0F17] px-3 font-mono text-xs text-slate-100 focus:border-sky-500 focus:outline-none"
          >
            {AVAILABLE_PACKAGES.map((p) => (
              <option key={p} value={p}>
                {p}
              </option>
            ))}
          </select>
          <button
            type="button"
            disabled={running}
            onClick={() => void runPkgCommand('add', selectedPkg)}
            className="h-9 rounded-md bg-sky-500 px-3.5 font-mono text-xs font-semibold text-slate-950 hover:bg-sky-400 disabled:opacity-50 whitespace-nowrap shrink-0 cursor-pointer"
          >
            astra add {selectedPkg}
          </button>
          <button
            type="button"
            disabled={running}
            onClick={() => void runPkgCommand('remove', selectedPkg)}
            className="h-9 rounded-md border border-[#232D3F] bg-[#0B0F17] px-3.5 font-mono text-xs text-slate-300 hover:text-white disabled:opacity-50 whitespace-nowrap shrink-0 cursor-pointer"
          >
            astra remove {selectedPkg}
          </button>
        </div>
      </section>

      {/* Terminal + Manifest + Lockfile */}
      <div className="grid grid-cols-1 gap-6 lg:grid-cols-2">
        <section className="flex flex-col rounded-lg border border-[#232D3F] bg-[#0B0F17]">
          <div className="flex items-center justify-between border-b border-[#232D3F] bg-[#111827] px-4 py-2.5">
            <div className="flex items-center gap-2 text-xs font-medium text-slate-300">
              <Terminal className="h-3.5 w-3.5 text-slate-400" />
              <span>CLI Output</span>
            </div>
            <button
              type="button"
              onClick={() => setTerminalLog('')}
              className="text-xs text-slate-400 hover:text-slate-200 cursor-pointer"
            >
              Clear
            </button>
          </div>
          <pre className="h-[380px] overflow-auto p-4 font-mono text-xs leading-6 text-slate-200 whitespace-pre-wrap">
            {terminalLog || '$ ready'}
          </pre>
        </section>

        <div className="space-y-6">
          <section className="rounded-lg border border-[#232D3F] bg-[#0B0F17]">
            <div className="border-b border-[#232D3F] bg-[#111827] px-4 py-2.5 font-mono text-xs font-medium text-slate-300">
              astra.toml
            </div>
            <pre className="h-[155px] overflow-auto p-4 font-mono text-xs leading-6 text-slate-200">
              {manifest || '# Run astra new myproject or astra build to inspect astra.toml'}
            </pre>
          </section>

          <section className="rounded-lg border border-[#232D3F] bg-[#0B0F17]">
            <div className="border-b border-[#232D3F] bg-[#111827] px-4 py-2.5 font-mono text-xs font-medium text-slate-300">
              astra.lock (SHA-256 Integrity)
            </div>
            <pre className="h-[155px] overflow-auto p-4 font-mono text-xs leading-6 text-slate-200">
              {lockfile || '// Lockfile updates automatically on astra add / remove / update'}
            </pre>
          </section>
        </div>
      </div>
    </div>
  );
}
