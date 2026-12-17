import { useState } from 'react';
import { Download } from 'lucide-react';
import { ASTRA_EXAMPLES } from './data/ecosystemData';
import { CompileResult } from './types/astra';
import StudioIDE from './components/StudioIDE';
import ArchitectureView from './components/ArchitectureView';
import AgentsView from './components/AgentsView';
import PackagesView from './components/PackagesView';
import DocsView from './components/DocsView';

type ActiveSection = 'studio' | 'architecture' | 'agents' | 'packages' | 'docs';

const NAV_ITEMS: Array<{ id: ActiveSection; label: string }> = [
  { id: 'studio', label: 'Studio IDE' },
  { id: 'architecture', label: 'Architecture' },
  { id: 'agents', label: 'Agents' },
  { id: 'packages', label: 'Packages' },
  { id: 'docs', label: 'Docs' },
];

export default function App() {
  const [section, setSection] = useState<ActiveSection>('studio');
  const [activeFilename, setActiveFilename] = useState(ASTRA_EXAMPLES[0].filename);
  const [sourceCode, setSourceCode] = useState(ASTRA_EXAMPLES[0].code);
  const [compileResult, setCompileResult] = useState<CompileResult | null>(null);

  return (
    <div className="min-h-screen bg-[#0B0F17] text-slate-100">
      {/* 3-Zone Top Bar Contract */}
      <header className="flex items-center justify-between gap-8 border-b border-[#232D3F] bg-[#0E1420] px-6 py-3">
        {/* Zone 1: Single-line wordmark */}
        <button
          type="button"
          onClick={() => setSection('studio')}
          className="text-lg font-bold tracking-tight text-slate-50 whitespace-nowrap shrink-0 cursor-pointer"
        >
          Arun-Atto-Lang
        </button>

        {/* Zone 2: 5 clean single-line navigation links */}
        <nav className="flex items-center gap-6 overflow-x-auto text-sm font-medium">
          {NAV_ITEMS.map((item) => {
            const active = section === item.id;
            return (
              <button
                key={item.id}
                type="button"
                onClick={() => setSection(item.id)}
                className={`border-b-2 py-1 transition-colors whitespace-nowrap shrink-0 cursor-pointer ${
                  active
                    ? 'border-sky-400 text-slate-50'
                    : 'border-transparent text-slate-400 hover:text-slate-200'
                }`}
              >
                {item.label}
              </button>
            );
          })}
        </nav>

        {/* Zone 3: 1 primary CTA */}
        <div className="shrink-0">
          <a
            href="/api/repo/download"
            download="Arun-Atto-Lang-v0.1.0.zip"
            className="flex items-center gap-2 rounded-md bg-sky-500 px-4 py-2 text-xs font-semibold text-slate-950 hover:bg-sky-400 transition-colors whitespace-nowrap shrink-0"
          >
            <Download className="h-3.5 w-3.5" />
            <span>Download Repo</span>
          </a>
        </div>
      </header>

      <main>
        {section === 'studio' && (
          <StudioIDE
            sourceCode={sourceCode}
            setSourceCode={setSourceCode}
            activeFilename={activeFilename}
            setActiveFilename={setActiveFilename}
            compileResult={compileResult}
            setCompileResult={setCompileResult}
          />
        )}
        {section === 'architecture' && <ArchitectureView />}
        {section === 'agents' && <AgentsView sourceCode={sourceCode} compileResult={compileResult} />}
        {section === 'packages' && <PackagesView />}
        {section === 'docs' && <DocsView />}
      </main>
    </div>
  );
}
