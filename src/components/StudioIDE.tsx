import React, { useEffect, useMemo, useState } from 'react';
import {
  AlertCircle,
  CheckCircle2,
  ChevronDown,
  ChevronRight,
  FileCode2,
  Folder,
  FolderOpen,
  Play,
  Plus,
  ShieldCheck,
  Terminal,
  Trash2,
} from 'lucide-react';
import { ASTRA_EXAMPLES } from '../data/ecosystemData';
import { AstNode, CompileResult, RepoNode } from '../types/astra';
import SyntaxCodeEditor from './SyntaxCodeEditor';

interface LocalFile {
  id: string;
  filename: string;
  code: string;
}

interface StudioIDEProps {
  sourceCode: string;
  setSourceCode: (code: string) => void;
  activeFilename: string;
  setActiveFilename: (name: string) => void;
  compileResult: CompileResult | null;
  setCompileResult: (res: CompileResult | null) => void;
}

const LOCAL_FILES_KEY = 'astraforge_local_files_v1';

function AstTreeNode({ label, node, depth = 0 }: { label: string; node: AstNode; depth?: number }) {
  const [open, setOpen] = useState(depth < 3);

  const summary = useMemo(() => {
    if (node.node) return node.node;
    if (node.name && node.returnType) return `fn ${node.name}() -> ${node.returnType}`;
    if (node.name) return node.name;
    return 'Node';
  }, [node]);

  const childEntries = useMemo(() => {
    const entries: Array<{ key: string; val: AstNode }> = [];
    if (Array.isArray(node.structs)) {
      node.structs.forEach((s, i) => entries.push({ key: `struct[${i}]`, val: s }));
    }
    if (Array.isArray(node.functions)) {
      node.functions.forEach((f, i) => entries.push({ key: `function[${i}]`, val: f }));
    }
    if (node.body) entries.push({ key: 'body', val: node.body });
    if (Array.isArray(node.statements)) {
      node.statements.forEach((s, i) => entries.push({ key: `stmt[${i}]`, val: s }));
    }
    if (node.initializer) entries.push({ key: 'init', val: node.initializer });
    if (node.condition) entries.push({ key: 'cond', val: node.condition });
    if (node.then) entries.push({ key: 'then', val: node.then });
    if (node.else) entries.push({ key: 'else', val: node.else });
    if (node.left) entries.push({ key: 'left', val: node.left });
    if (node.right) entries.push({ key: 'right', val: node.right });
    if (node.operand) entries.push({ key: 'operand', val: node.operand });
    if (node.expr) entries.push({ key: 'expr', val: node.expr });
    if (node.object) entries.push({ key: 'object', val: node.object });
    if (Array.isArray(node.args)) {
      node.args.forEach((a, i) => entries.push({ key: `arg[${i}]`, val: a }));
    }
    return entries;
  }, [node]);

  const metaBits: string[] = [];
  if (node.type) metaBits.push(node.type);
  if (node.name && node.node) metaBits.push(node.name);
  if (node.callee) metaBits.push(node.callee);
  if (node.op) metaBits.push(`op:${node.op}`);
  if (node.value !== undefined) metaBits.push(JSON.stringify(node.value));
  if (node.line !== undefined) metaBits.push(`L${node.line}`);

  return (
    <div className="font-mono text-xs leading-6">
      <button
        type="button"
        onClick={() => childEntries.length > 0 && setOpen(!open)}
        className={`flex w-full items-center gap-1.5 rounded px-1.5 py-0.5 text-left transition-colors ${
          childEntries.length > 0 ? 'hover:bg-slate-800/70 cursor-pointer' : 'cursor-default'
        }`}
      >
        {childEntries.length > 0 ? (
          open ? (
            <ChevronDown className="h-3.5 w-3.5 shrink-0 text-slate-500" />
          ) : (
            <ChevronRight className="h-3.5 w-3.5 shrink-0 text-slate-500" />
          )
        ) : (
          <span className="inline-block w-3.5 shrink-0" />
        )}
        <span className="text-slate-500">{label}</span>
        <span className="text-sky-400 font-medium">{summary}</span>
        {metaBits.length > 0 && <span className="text-slate-400 truncate">· {metaBits.join(' · ')}</span>}
      </button>
      {open && childEntries.length > 0 && (
        <div className="ml-4 border-l border-[#232D3F] pl-2">
          {childEntries.map((child, idx) => (
            <AstTreeNode key={`${child.key}-${idx}`} label={child.key} node={child.val} depth={depth + 1} />
          ))}
        </div>
      )}
    </div>
  );
}

function RepoTreeItem({
  node,
  selectedRepoPath,
  onSelectFile,
  depth = 0,
}: {
  node: RepoNode;
  selectedRepoPath: string | null;
  onSelectFile: (path: string) => void;
  depth?: number;
}) {
  const [expanded, setExpanded] = useState(depth < 1);

  if (node.type === 'dir') {
    return (
      <div>
        <button
          type="button"
          onClick={() => setExpanded(!expanded)}
          className="flex w-full items-center gap-1.5 rounded px-2 py-1 text-left text-xs text-slate-300 hover:bg-slate-800/60"
          style={{ paddingLeft: `${depth * 12 + 8}px` }}
        >
          {expanded ? (
            <FolderOpen className="h-3.5 w-3.5 shrink-0 text-sky-400" />
          ) : (
            <Folder className="h-3.5 w-3.5 shrink-0 text-slate-400" />
          )}
          <span className="truncate font-medium">{node.name}</span>
        </button>
        {expanded &&
          node.children?.map((child) => (
            <RepoTreeItem
              key={child.path}
              node={child}
              selectedRepoPath={selectedRepoPath}
              onSelectFile={onSelectFile}
              depth={depth + 1}
            />
          ))}
      </div>
    );
  }

  const active = selectedRepoPath === node.path;
  return (
    <button
      type="button"
      onClick={() => onSelectFile(node.path)}
      className={`flex w-full items-center justify-between gap-2 rounded px-2 py-1 text-left text-xs transition-colors ${
        active ? 'bg-sky-500/15 text-sky-300' : 'text-slate-400 hover:bg-slate-800/60 hover:text-slate-200'
      }`}
      style={{ paddingLeft: `${depth * 12 + 8}px` }}
    >
      <span className="flex items-center gap-1.5 truncate">
        <FileCode2 className="h-3.5 w-3.5 shrink-0" />
        <span className="truncate">{node.name}</span>
      </span>
      {node.language && <span className="shrink-0 text-[11px] text-slate-500">{node.language}</span>}
    </button>
  );
}

export default function StudioIDE({
  sourceCode,
  setSourceCode,
  activeFilename,
  setActiveFilename,
  compileResult,
  setCompileResult,
}: StudioIDEProps) {
  const [sidebarMode, setSidebarMode] = useState<'programs' | 'repo'>('programs');
  const [inspectorTab, setInspectorTab] = useState<'console' | 'tokens' | 'ast' | 'astra-ir' | 'llvm-ir'>('console');
  const [targetTriple, setTargetTriple] = useState<'x86_64-unknown-linux-gnu' | 'aarch64-unknown-linux-gnu'>(
    'x86_64-unknown-linux-gnu'
  );
  const [optimizeIR, setOptimizeIR] = useState(true);
  const [isCompiling, setIsCompiling] = useState(false);
  const [compileError, setCompileError] = useState<string | null>(null);

  // Local custom .astra files persisted in localStorage
  const [localFiles, setLocalFiles] = useState<LocalFile[]>(() => {
    try {
      const saved = localStorage.getItem(LOCAL_FILES_KEY);
      return saved ? JSON.parse(saved) : [];
    } catch {
      return [];
    }
  });
  const [activeLocalId, setActiveLocalId] = useState<string | null>(null);

  // Repository explorer state
  const [repoTree, setRepoTree] = useState<RepoNode[]>([]);
  const [langBytes, setLangBytes] = useState<Record<string, number>>({});
  const [repoFileView, setRepoFileView] = useState<{ path: string; language: string; content: string } | null>(null);
  const [repoLoading, setRepoLoading] = useState(false);

  useEffect(() => {
    try {
      localStorage.setItem(LOCAL_FILES_KEY, JSON.stringify(localFiles));
    } catch {
      // ignore storage quota issues
    }
  }, [localFiles]);

  useEffect(() => {
    setRepoLoading(true);
    fetch('/api/repo/tree')
      .then((r) => r.json())
      .then((data) => {
        if (Array.isArray(data.tree)) setRepoTree(data.tree);
        if (data.langBytes) setLangBytes(data.langBytes);
      })
      .catch(() => {})
      .finally(() => setRepoLoading(false));
  }, []);

  const runCompile = async (execute = true) => {
    setIsCompiling(true);
    setCompileError(null);
    try {
      const res = await fetch('/api/compile', {
        method: 'POST',
        headers: { 'Content-Type': 'application/json' },
        body: JSON.stringify({
          code: sourceCode,
          targetTriple,
          optimize: optimizeIR,
          execute,
        }),
      });
      const data = await res.json();
      if (!res.ok) {
        setCompileError(data.error || 'Compilation failed.');
      } else {
        setCompileResult(data);
      }
    } catch (err) {
      setCompileError(err instanceof Error ? err.message : 'Network error during compilation');
    } finally {
      setIsCompiling(false);
    }
  };

  // Run initial Hello World compilation on first mount so Output & IR are immediately live
  useEffect(() => {
    if (!compileResult) {
      void runCompile(true);
    }
    // eslint-disable-next-line react-hooks/exhaustive-deps
  }, []);

  const handleSelectExample = (ex: (typeof ASTRA_EXAMPLES)[number]) => {
    setRepoFileView(null);
    setActiveLocalId(null);
    setActiveFilename(ex.filename);
    setSourceCode(ex.code);
  };

  const handleCreateLocalFile = () => {
    const idx = localFiles.length + 1;
    const fname = `scratch_${idx}.astra`;
    const newFile: LocalFile = {
      id: `local_${Date.now()}`,
      filename: fname,
      code: `fn main() -> int {\n    print("Testing ${fname}");\n    return 0;\n}`,
    };
    setLocalFiles([...localFiles, newFile]);
    setRepoFileView(null);
    setActiveLocalId(newFile.id);
    setActiveFilename(newFile.filename);
    setSourceCode(newFile.code);
  };

  const handleUpdateSource = (next: string) => {
    setSourceCode(next);
    if (activeLocalId) {
      setLocalFiles((prev) => prev.map((f) => (f.id === activeLocalId ? { ...f, code: next } : f)));
    }
  };

  const handleDeleteLocalFile = (id: string, e: React.MouseEvent) => {
    e.stopPropagation();
    const filtered = localFiles.filter((f) => f.id !== id);
    setLocalFiles(filtered);
    if (activeLocalId === id) {
      handleSelectExample(ASTRA_EXAMPLES[0]);
    }
  };

  const handleSelectRepoFile = async (relPath: string) => {
    try {
      const res = await fetch(`/api/repo/file?path=${encodeURIComponent(relPath)}`);
      const data = await res.json();
      if (res.ok) {
        if (relPath.endsWith('.astra')) {
          setRepoFileView(null);
          setActiveLocalId(null);
          setActiveFilename(relPath.split('/').pop() || relPath);
          setSourceCode(data.content);
        } else {
          setRepoFileView(data);
        }
      }
    } catch {
      // ignore
    }
  };

  const lineCount = useMemo(() => {
    const text = repoFileView ? repoFileView.content : sourceCode;
    return Math.max(1, text.split('\n').length);
  }, [repoFileView, sourceCode]);

  const errorLines = useMemo(() => {
    const set = new Set<number>();
    compileResult?.diagnostics.forEach((d) => {
      if (d.severity === 'error') set.add(d.line);
    });
    return set;
  }, [compileResult]);

  const topLanguages = useMemo(() => {
    const entries = Object.entries(langBytes).sort((a, b) => b[1] - a[1]);
    const total = entries.reduce((acc, [, v]) => acc + v, 0) || 1;
    return entries.slice(0, 6).map(([lang, bytes]) => ({
      lang,
      pct: ((bytes / total) * 100).toFixed(1),
    }));
  }, [langBytes]);

  return (
    <div className="flex h-[calc(100vh-57px)] min-h-[640px] w-full flex-col bg-[#0B0F17]">
      {/* Workspace Action Bar */}
      <div className="flex flex-wrap items-center justify-between gap-4 border-b border-[#232D3F] bg-[#111827] px-4 py-2.5">
        <div className="flex items-center gap-3 text-xs text-slate-400">
          <span className="font-mono font-medium text-slate-200">
            {repoFileView ? repoFileView.path : activeFilename}
          </span>
          <span aria-hidden="true">·</span>
          <span>{repoFileView ? `${repoFileView.language} (Monorepo Read-Only)` : 'Astra Source · C++20 afc'}</span>
          {repoFileView && (
            <button
              type="button"
              onClick={() => setRepoFileView(null)}
              className="ml-2 text-sky-400 hover:text-sky-300 underline whitespace-nowrap shrink-0 cursor-pointer"
            >
              Return to Astra Editor
            </button>
          )}
        </div>

        <div className="flex flex-wrap items-center gap-2.5">
          <select
            aria-label="Target architecture triple"
            value={targetTriple}
            onChange={(e) =>
              setTargetTriple(e.target.value as 'x86_64-unknown-linux-gnu' | 'aarch64-unknown-linux-gnu')
            }
            className="h-9 rounded-md border border-[#232D3F] bg-[#0B0F17] px-2.5 font-mono text-xs text-slate-200 focus:border-sky-500 focus:outline-none"
          >
            <option value="x86_64-unknown-linux-gnu">Target: x86_64-linux-gnu</option>
            <option value="aarch64-unknown-linux-gnu">Target: aarch64-linux-gnu</option>
          </select>

          <button
            type="button"
            onClick={() => setOptimizeIR(!optimizeIR)}
            className={`h-9 rounded-md border px-3 font-mono text-xs transition-colors whitespace-nowrap shrink-0 cursor-pointer ${
              optimizeIR
                ? 'border-sky-500/40 bg-sky-500/10 text-sky-300'
                : 'border-[#232D3F] bg-[#0B0F17] text-slate-400 hover:text-slate-200'
            }`}
          >
            {optimizeIR ? 'Opt: -O1 (Fold + DCE)' : 'Opt: -O0 (Unoptimized)'}
          </button>

          <button
            type="button"
            disabled={isCompiling}
            onClick={() => runCompile(false)}
            className="flex h-9 items-center gap-1.5 rounded-md border border-[#232D3F] bg-[#161E2E] px-3 text-xs font-medium text-slate-200 hover:bg-slate-800 disabled:opacity-50 whitespace-nowrap shrink-0 cursor-pointer"
          >
            <ShieldCheck className="h-3.5 w-3.5 text-slate-300" />
            <span>Check Types</span>
          </button>

          <button
            type="button"
            disabled={isCompiling}
            onClick={() => runCompile(true)}
            className="flex h-9 items-center gap-1.5 rounded-md bg-sky-500 px-4 text-xs font-semibold text-slate-950 hover:bg-sky-400 disabled:opacity-50 whitespace-nowrap shrink-0 cursor-pointer"
          >
            <Play className="h-3.5 w-3.5 fill-current" />
            <span>{isCompiling ? 'Compiling...' : 'Compile & Run'}</span>
          </button>
        </div>
      </div>

      {/* Main 3-Pane IDE Grid */}
      <div className="grid flex-1 grid-cols-1 overflow-hidden lg:grid-cols-[260px_minmax(0,1fr)_minmax(0,1fr)]">
        {/* Left Sidebar: File & Monorepo Explorer */}
        <aside className="flex flex-col overflow-hidden border-b border-[#232D3F] bg-[#0E1420] lg:border-b-0 lg:border-r">
          <div className="flex items-center gap-1 border-b border-[#232D3F] p-2">
            <button
              type="button"
              onClick={() => setSidebarMode('programs')}
              className={`flex-1 rounded px-2.5 py-1.5 text-xs font-medium transition-colors whitespace-nowrap shrink-0 cursor-pointer ${
                sidebarMode === 'programs' ? 'bg-[#1B2436] text-slate-100' : 'text-slate-400 hover:text-slate-200'
              }`}
            >
              Astra Files
            </button>
            <button
              type="button"
              onClick={() => setSidebarMode('repo')}
              className={`flex-1 rounded px-2.5 py-1.5 text-xs font-medium transition-colors whitespace-nowrap shrink-0 cursor-pointer ${
                sidebarMode === 'repo' ? 'bg-[#1B2436] text-slate-100' : 'text-slate-400 hover:text-slate-200'
              }`}
            >
              Monorepo
            </button>
          </div>

          <div className="flex-1 overflow-y-auto p-2.5">
            {sidebarMode === 'programs' ? (
              <div className="space-y-4">
                <div>
                  <div className="mb-1.5 flex items-center justify-between px-1.5">
                    <span className="text-xs font-semibold text-slate-300">Milestone Examples</span>
                  </div>
                  <div className="space-y-1">
                    {ASTRA_EXAMPLES.map((ex) => {
                      const active = !repoFileView && !activeLocalId && activeFilename === ex.filename;
                      return (
                        <button
                          key={ex.id}
                          type="button"
                          onClick={() => handleSelectExample(ex)}
                          className={`w-full rounded-md px-2.5 py-2 text-left transition-colors cursor-pointer ${
                            active
                              ? 'bg-sky-500/15 text-sky-200'
                              : 'text-slate-300 hover:bg-slate-800/60 hover:text-white'
                          }`}
                        >
                          <div className="font-mono text-xs font-medium">{ex.filename}</div>
                          <div className="mt-0.5 text-[11px] text-slate-400 line-clamp-1">{ex.title}</div>
                        </button>
                      );
                    })}
                  </div>
                </div>

                <div>
                  <div className="mb-1.5 flex items-center justify-between px-1.5">
                    <span className="text-xs font-semibold text-slate-300">Local Workspace</span>
                    <button
                      type="button"
                      onClick={handleCreateLocalFile}
                      className="flex items-center gap-1 rounded px-1.5 py-0.5 text-[11px] text-sky-400 hover:bg-slate-800 cursor-pointer"
                    >
                      <Plus className="h-3 w-3" />
                      <span>New</span>
                    </button>
                  </div>
                  {localFiles.length === 0 ? (
                    <p className="px-2 py-2 text-xs text-slate-500">
                      Create local .astra files saved automatically in browser storage.
                    </p>
                  ) : (
                    <div className="space-y-1">
                      {localFiles.map((lf) => {
                        const active = !repoFileView && activeLocalId === lf.id;
                        return (
                          <div
                            key={lf.id}
                            onClick={() => {
                              setRepoFileView(null);
                              setActiveLocalId(lf.id);
                              setActiveFilename(lf.filename);
                              setSourceCode(lf.code);
                            }}
                            className={`flex items-center justify-between rounded-md px-2.5 py-1.5 text-xs cursor-pointer ${
                              active ? 'bg-sky-500/15 text-sky-200' : 'text-slate-300 hover:bg-slate-800/60'
                            }`}
                          >
                            <span className="font-mono truncate">{lf.filename}</span>
                            <button
                              type="button"
                              aria-label={`Delete ${lf.filename}`}
                              onClick={(e) => handleDeleteLocalFile(lf.id, e)}
                              className="text-slate-500 hover:text-red-400 p-0.5"
                            >
                              <Trash2 className="h-3 w-3" />
                            </button>
                          </div>
                        );
                      })}
                    </div>
                  )}
                </div>
              </div>
            ) : (
              <div className="space-y-3">
                {topLanguages.length > 0 && (
                  <div className="border-b border-[#232D3F] pb-2.5 px-1">
                    <div className="mb-1 text-xs font-semibold text-slate-300">Repository Languages</div>
                    <div className="space-y-1 text-[11px] text-slate-400 font-mono tabular-nums">
                      {topLanguages.map((item) => (
                        <div key={item.lang} className="flex items-center justify-between">
                          <span>{item.lang}</span>
                          <span className="text-slate-300">{item.pct}%</span>
                        </div>
                      ))}
                    </div>
                  </div>
                )}
                {repoLoading ? (
                  <p className="px-2 text-xs text-slate-500">Loading Arun-Atto-Lang repository...</p>
                ) : (
                  <div className="space-y-0.5">
                    {repoTree.map((node) => (
                      <RepoTreeItem
                        key={node.path}
                        node={node}
                        selectedRepoPath={repoFileView?.path || null}
                        onSelectFile={handleSelectRepoFile}
                      />
                    ))}
                  </div>
                )}
              </div>
            )}
          </div>
        </aside>

        {/* Center Pane: Live Syntax-Highlighted Code Editor */}
        <section className="flex flex-col overflow-hidden border-b border-[#232D3F] bg-[#0B0F17] lg:border-b-0 lg:border-r">
          {repoFileView ? (
            <SyntaxCodeEditor
              value={repoFileView.content}
              language={repoFileView.language}
              readOnly={true}
              ariaLabel={`Read-only viewer for ${repoFileView.path}`}
            />
          ) : (
            <SyntaxCodeEditor
              value={sourceCode}
              onChange={handleUpdateSource}
              onRunShortcut={() => void runCompile(true)}
              language="Astra"
              errorLines={errorLines}
              ariaLabel="Astra Source Code Editor"
            />
          )}

          <div className="flex items-center justify-between border-t border-[#232D3F] bg-[#0E1420] px-4 py-1.5 text-[11px] text-slate-400 font-mono tabular-nums">
            <span>{lineCount} lines · UTF-8</span>
            <span>Shortcut: Ctrl/Cmd + Enter to Compile & Run</span>
          </div>
        </section>

        {/* Right Pane: Compilation Stages & Execution Output */}
        <section className="flex flex-col overflow-hidden bg-[#0E1420]">
          <div className="flex items-center gap-1 overflow-x-auto border-b border-[#232D3F] bg-[#111827] px-3 py-2">
            {(
              [
                ['console', 'Output'],
                ['tokens', 'Tokens'],
                ['ast', 'AST'],
                ['astra-ir', 'Astra IR'],
                ['llvm-ir', 'LLVM IR'],
              ] as const
            ).map(([key, label]) => (
              <button
                key={key}
                type="button"
                onClick={() => setInspectorTab(key)}
                className={`rounded-md px-3 py-1.5 text-xs font-medium transition-colors whitespace-nowrap shrink-0 cursor-pointer ${
                  inspectorTab === key
                    ? 'bg-sky-500/15 text-sky-300'
                    : 'text-slate-400 hover:bg-slate-800/60 hover:text-slate-200'
                }`}
              >
                {label}
              </button>
            ))}
          </div>

          <div className="flex-1 overflow-y-auto p-4">
            {compileError && (
              <div className="mb-4 rounded-md border border-red-500/30 bg-red-500/10 p-3 text-xs text-red-300">
                <div className="flex items-center gap-2 font-semibold">
                  <AlertCircle className="h-4 w-4 shrink-0" />
                  <span>Compiler Invocation Error</span>
                </div>
                <p className="mt-1 font-mono">{compileError}</p>
              </div>
            )}

            {!compileResult ? (
              <div className="flex h-full items-center justify-center text-xs text-slate-400">
                Click Compile & Run to inspect compiler stages and executable output.
              </div>
            ) : inspectorTab === 'console' ? (
              <div className="space-y-4">
                {/* Real Compilation Summary */}
                <div className="rounded-md border border-[#232D3F] bg-[#111827] p-3.5">
                  <div className="flex flex-wrap items-center justify-between gap-2">
                    <div className="flex items-center gap-2 text-xs font-semibold">
                      {compileResult.success ? (
                        <>
                          <CheckCircle2 className="h-4 w-4 text-emerald-400" />
                          <span className="text-emerald-300">Compilation Succeeded</span>
                        </>
                      ) : (
                        <>
                          <AlertCircle className="h-4 w-4 text-red-400" />
                          <span className="text-red-300">Compilation Failed</span>
                        </>
                      )}
                    </div>
                    <div className="font-mono text-[11px] text-slate-400 tabular-nums">
                      Lex {compileResult.timingsUs.lexer}µs · Parse {compileResult.timingsUs.parser}µs · Sem{' '}
                      {compileResult.timingsUs.semantic}µs · IR/LLVM {compileResult.timingsUs.codegen}µs
                    </div>
                  </div>
                  <div className="mt-2 text-[11px] text-slate-400">
                    Target: <span className="font-mono text-slate-300">{compileResult.targetTriple}</span> ·{' '}
                    {compileResult.execution.backendNote}
                  </div>
                </div>

                {/* Diagnostics */}
                {compileResult.diagnostics.length > 0 && (
                  <div className="rounded-md border border-red-500/30 bg-red-950/20 p-3.5">
                    <div className="mb-2 text-xs font-semibold text-red-300">
                      Compiler Diagnostics ({compileResult.diagnostics.length})
                    </div>
                    <div className="space-y-2">
                      {compileResult.diagnostics.map((d, i) => (
                        <div key={i} className="font-mono text-xs text-red-200">
                          <span className="text-red-400">
                            Line {d.line}:{d.column} [{d.stage} {d.severity}]
                          </span>{' '}
                          {d.message}
                        </div>
                      ))}
                    </div>
                  </div>
                )}

                {/* Program Stdout / Stderr */}
                <div className="rounded-md border border-[#232D3F] bg-[#0B0F17]">
                  <div className="flex items-center justify-between border-b border-[#232D3F] px-3.5 py-2">
                    <div className="flex items-center gap-2 text-xs font-medium text-slate-300">
                      <Terminal className="h-3.5 w-3.5 text-slate-400" />
                      <span>Executable Output</span>
                    </div>
                    {compileResult.execution.ran && (
                      <span className="font-mono text-[11px] text-slate-400 tabular-nums">
                        Exit {compileResult.execution.exitCode} · {compileResult.execution.durationMs} ms
                      </span>
                    )}
                  </div>
                  <div className="p-3.5 font-mono text-xs leading-6">
                    {compileResult.execution.ran ? (
                      <>
                        {compileResult.execution.stdout ? (
                          <pre className="whitespace-pre-wrap text-slate-100">{compileResult.execution.stdout}</pre>
                        ) : (
                          <span className="text-slate-500">(Program produced no stdout output)</span>
                        )}
                        {compileResult.execution.stderr && (
                          <pre className="mt-2 whitespace-pre-wrap text-red-300">{compileResult.execution.stderr}</pre>
                        )}
                      </>
                    ) : (
                      <span className="text-slate-500">
                        {compileResult.success
                          ? 'Type check completed. Click Compile & Run to execute native binary.'
                          : 'Fix compiler diagnostics above before native execution.'}
                      </span>
                    )}
                  </div>
                </div>
              </div>
            ) : inspectorTab === 'tokens' ? (
              <div className="rounded-md border border-[#232D3F] bg-[#0B0F17] overflow-hidden">
                <table className="w-full text-left font-mono text-xs tabular-nums">
                  <thead className="border-b border-[#232D3F] bg-[#111827] text-slate-400">
                    <tr>
                      <th className="px-3 py-2 font-medium">Loc</th>
                      <th className="px-3 py-2 font-medium">Token Kind</th>
                      <th className="px-3 py-2 font-medium">Lexeme</th>
                    </tr>
                  </thead>
                  <tbody className="divide-y divide-[#1A2232]">
                    {compileResult.tokens.map((tok, idx) => (
                      <tr key={idx} className="hover:bg-slate-800/40">
                        <td className="px-3 py-1.5 text-slate-500">
                          {tok.line}:{tok.column}
                        </td>
                        <td className="px-3 py-1.5 text-sky-300">{tok.kind}</td>
                        <td className="px-3 py-1.5 text-slate-200">{tok.lexeme || '⟨EOF⟩'}</td>
                      </tr>
                    ))}
                  </tbody>
                </table>
              </div>
            ) : inspectorTab === 'ast' ? (
              <div className="rounded-md border border-[#232D3F] bg-[#0B0F17] p-3">
                <AstTreeNode label="program" node={compileResult.ast} />
              </div>
            ) : inspectorTab === 'astra-ir' ? (
              <div className="space-y-3">
                <div className="flex flex-wrap items-center justify-between gap-2 rounded-md border border-[#232D3F] bg-[#111827] px-3.5 py-2.5 text-xs text-slate-300 font-mono tabular-nums">
                  <span>
                    Instructions: {compileResult.optimization.instructionsBefore} →{' '}
                    {compileResult.optimization.instructionsAfter}
                  </span>
                  <span>
                    Constants Folded: {compileResult.optimization.constantsFolded} · Dead Removed:{' '}
                    {compileResult.optimization.deadInstructionsRemoved}
                  </span>
                </div>
                <pre className="overflow-auto rounded-md border border-[#232D3F] bg-[#0B0F17] p-3.5 font-mono text-xs leading-6 text-slate-200">
                  {compileResult.astraIR || '; Fix diagnostics to generate Astra IR'}
                </pre>
              </div>
            ) : (
              <div className="space-y-3">
                <div className="flex items-center justify-between rounded-md border border-[#232D3F] bg-[#111827] px-3.5 py-2 text-xs text-slate-400">
                  <span>Generated LLVM IR Module (.ll)</span>
                  <span className="font-mono text-slate-300">{compileResult.targetTriple}</span>
                </div>
                <pre className="overflow-auto rounded-md border border-[#232D3F] bg-[#0B0F17] p-3.5 font-mono text-xs leading-6 text-slate-200">
                  {compileResult.llvmIR || '; Fix diagnostics to emit LLVM IR'}
                </pre>
              </div>
            )}
          </div>
        </section>
      </div>
    </div>
  );
}
