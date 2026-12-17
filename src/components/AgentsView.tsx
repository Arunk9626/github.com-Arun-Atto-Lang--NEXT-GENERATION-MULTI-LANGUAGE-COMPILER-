import { useState } from 'react';
import { Bot, GitBranch, Send } from 'lucide-react';
import { AGENT_PROFILES } from '../data/ecosystemData';
import { AgentId, CompileResult } from '../types/astra';

interface AgentsViewProps {
  sourceCode: string;
  compileResult: CompileResult | null;
}

interface ChatMessage {
  role: 'user' | 'agent';
  agentTitle?: string;
  text: string;
}

const QUICK_PROMPTS: Array<{ label: string; prompt: string }> = [
  {
    label: 'Review current Astra code',
    prompt: 'Review the current Astra source code and its compiler diagnostics for correctness, edge cases, and clarity.',
  },
  {
    label: 'Explain Astra IR & LLVM lowering',
    prompt: 'Explain how the Astra IR optimizer folds constants and lowers this program into LLVM IR.',
  },
  {
    label: 'Audit FFI & package boundaries',
    prompt: 'Identify key security checks needed when bridging Astra native libraries across C, Rust, and Python FFI.',
  },
  {
    label: 'Draft Phase 3 ADR',
    prompt: 'Outline an Architecture Decision Record for adding modules and generic functions in Phase 3 without breaking v0.1.',
  },
];

export default function AgentsView({ sourceCode, compileResult }: AgentsViewProps) {
  const [selectedAgent, setSelectedAgent] = useState<AgentId>('architect');
  const [includeEditorContext, setIncludeEditorContext] = useState(true);
  const [promptInput, setPromptInput] = useState('');
  const [loading, setLoading] = useState(false);
  const [errorMsg, setErrorMsg] = useState<string | null>(null);
  const [messages, setMessages] = useState<ChatMessage[]>([]);

  const activeProfile = AGENT_PROFILES.find((a) => a.id === selectedAgent) || AGENT_PROFILES[0];

  const sendPrompt = async (textToSend?: string) => {
    const prompt = (textToSend ?? promptInput).trim();
    if (!prompt || loading) return;

    setErrorMsg(null);
    setMessages((prev) => [...prev, { role: 'user', text: prompt }]);
    if (!textToSend) setPromptInput('');
    setLoading(true);

    try {
      const res = await fetch('/api/agent', {
        method: 'POST',
        headers: { 'Content-Type': 'application/json' },
        body: JSON.stringify({
          agentId: selectedAgent,
          prompt,
          codeContext: includeEditorContext ? sourceCode : undefined,
          diagnosticsContext: includeEditorContext ? compileResult?.diagnostics : undefined,
        }),
      });
      const data = await res.json();
      if (!res.ok) {
        setErrorMsg(data.error || 'Agent request failed.');
      } else {
        setMessages((prev) => [
          ...prev,
          { role: 'agent', agentTitle: `${activeProfile.number}. ${activeProfile.title}`, text: data.reply },
        ]);
      }
    } catch (err) {
      setErrorMsg(err instanceof Error ? err.message : 'Network error calling Gemini agent');
    } finally {
      setLoading(false);
    }
  };

  return (
    <div className="mx-auto max-w-[1280px] space-y-8 px-6 py-10">
      <section className="space-y-2 border-b border-[#232D3F] pb-6">
        <p className="text-xs font-medium text-sky-400">
          Arun-Atto-Lang — NEXT-GENERATION MULTI-LANGUAGE COMPILER ECOSYSTEM · AI Engineering Team
        </p>
        <h1 className="text-3xl font-bold tracking-tight text-slate-50">
          Five Coordinated Agents with Strict Directory Ownership
        </h1>
        <p className="max-w-3xl text-sm leading-relaxed text-slate-300">
          Each engineering agent owns isolated directories and Git branches to prevent merge conflicts. Select any agent
          below to consult on architecture, C++20 compiler passes, runtime FFI, IDE tooling, or QA security checks via
          Gemini.
        </p>
      </section>

      <div className="grid grid-cols-1 gap-6 lg:grid-cols-[440px_minmax(0,1fr)]">
        {/* Left: 5-Agent Matrix Selector */}
        <div className="space-y-3">
          {AGENT_PROFILES.map((agent) => {
            const active = agent.id === selectedAgent;
            return (
              <button
                key={agent.id}
                type="button"
                onClick={() => setSelectedAgent(agent.id)}
                className={`w-full rounded-lg border p-4 text-left transition-colors cursor-pointer ${
                  active
                    ? 'border-sky-500/60 bg-[#161E2E]'
                    : 'border-[#232D3F] bg-[#111827] hover:border-slate-700'
                }`}
              >
                <div className="flex items-center justify-between gap-2">
                  <span className="text-sm font-semibold text-slate-100">
                    {agent.number}. {agent.title}
                  </span>
                  <span className="font-mono text-[11px] text-slate-400">{agent.primaryTech}</span>
                </div>

                <div className="mt-2 flex items-center gap-1.5 font-mono text-[11px] text-sky-400">
                  <GitBranch className="h-3 w-3 shrink-0" />
                  <span>{agent.branch}</span>
                  <span className="text-slate-500">·</span>
                  <span className="truncate text-slate-400">{agent.ownedPaths.join(', ')}</span>
                </div>

                <ul className="mt-2.5 space-y-1 text-xs text-slate-400">
                  {agent.responsibilities.map((r) => (
                    <li key={r} className="leading-relaxed">
                      • {r}
                    </li>
                  ))}
                </ul>
              </button>
            );
          })}
        </div>

        {/* Right: Interactive Gemini Agent Console */}
        <section className="flex h-[680px] flex-col rounded-lg border border-[#232D3F] bg-[#111827]">
          <div className="flex flex-wrap items-center justify-between gap-3 border-b border-[#232D3F] px-5 py-3.5">
            <div>
              <div className="text-sm font-semibold text-slate-100">
                {activeProfile.number}. {activeProfile.title}
              </div>
              <div className="font-mono text-[11px] text-slate-400">
                Branch: {activeProfile.branch} · Owns: {activeProfile.ownedPaths.join(' ')}
              </div>
            </div>

            <label className="flex items-center gap-2 text-xs text-slate-300 cursor-pointer">
              <input
                type="checkbox"
                checked={includeEditorContext}
                onChange={(e) => setIncludeEditorContext(e.target.checked)}
                className="h-4 w-4 rounded border-slate-600 bg-slate-900 accent-sky-500"
              />
              <span>Attach Studio Editor Code</span>
            </label>
          </div>

          {/* Quick Action Prompts */}
          <div className="flex flex-wrap gap-2 border-b border-[#232D3F] bg-[#0E1420] px-5 py-2.5">
            {QUICK_PROMPTS.map((qp) => (
              <button
                key={qp.label}
                type="button"
                disabled={loading}
                onClick={() => void sendPrompt(qp.prompt)}
                className="rounded-md border border-[#232D3F] bg-[#161E2E] px-2.5 py-1 text-xs text-slate-300 hover:border-sky-500/40 hover:text-white disabled:opacity-50 whitespace-nowrap shrink-0 cursor-pointer"
              >
                {qp.label}
              </button>
            ))}
          </div>

          {/* Conversation Log */}
          <div className="flex-1 space-y-4 overflow-y-auto p-5">
            {messages.length === 0 && !errorMsg && (
              <div className="flex h-full flex-col items-center justify-center text-center">
                <Bot className="h-8 w-8 text-slate-600" />
                <p className="mt-3 text-sm font-medium text-slate-300">
                  Consult {activeProfile.title}
                </p>
                <p className="mt-1 max-w-md text-xs text-slate-400">
                  Ask for code reviews, compiler pass explanations, FFI safety audits, or architectural decisions.
                </p>
              </div>
            )}

            {messages.map((msg, idx) => (
              <div
                key={idx}
                className={`rounded-lg border p-4 text-xs leading-relaxed ${
                  msg.role === 'user'
                    ? 'ml-12 border-sky-500/30 bg-sky-500/10 text-slate-100'
                    : 'mr-6 border-[#232D3F] bg-[#0B0F17] text-slate-200'
                }`}
              >
                <div className="mb-1.5 font-mono text-[11px] font-semibold text-slate-400">
                  {msg.role === 'user' ? 'Engineer' : msg.agentTitle}
                </div>
                <pre className="whitespace-pre-wrap font-sans text-[13px] leading-6">{msg.text}</pre>
              </div>
            ))}

            {loading && (
              <div className="rounded-lg border border-[#232D3F] bg-[#0B0F17] p-4 text-xs text-slate-400">
                {activeProfile.title} is analyzing...
              </div>
            )}

            {errorMsg && (
              <div className="rounded-lg border border-red-500/30 bg-red-500/10 p-3.5 text-xs text-red-300">
                {errorMsg}
              </div>
            )}
          </div>

          {/* Input Bar */}
          <form
            onSubmit={(e) => {
              e.preventDefault();
              void sendPrompt();
            }}
            className="flex items-center gap-2.5 border-t border-[#232D3F] p-4"
          >
            <input
              type="text"
              value={promptInput}
              onChange={(e) => setPromptInput(e.target.value)}
              placeholder={`Ask ${activeProfile.title}...`}
              className="h-10 flex-1 rounded-md border border-[#232D3F] bg-[#0B0F17] px-3.5 text-sm text-slate-100 placeholder:text-slate-500 focus:border-sky-500 focus:outline-none"
            />
            <button
              type="submit"
              disabled={loading || !promptInput.trim()}
              className="flex h-10 items-center gap-2 rounded-md bg-sky-500 px-4 text-xs font-semibold text-slate-950 hover:bg-sky-400 disabled:opacity-50 whitespace-nowrap shrink-0 cursor-pointer"
            >
              <Send className="h-3.5 w-3.5" />
              <span>Send</span>
            </button>
          </form>
        </section>
      </div>
    </div>
  );
}
