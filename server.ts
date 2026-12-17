import express from 'express';
import dotenv from 'dotenv';
import path from 'path';
import fs from 'fs';
import os from 'os';
import { execFile, execFileSync } from 'child_process';
import { promisify } from 'util';
import { fileURLToPath } from 'url';
import JSZip from 'jszip';
import { GoogleGenAI } from '@google/genai';

dotenv.config();

const execFileAsync = promisify(execFile);
const __filename = fileURLToPath(import.meta.url);
const __dirname = path.dirname(__filename);

const ROOT_DIR = __dirname;
const ASTRAFORGE_DIR = path.resolve(ROOT_DIR, 'astraforge');
const AFC_BIN = path.resolve(ASTRAFORGE_DIR, 'build', 'afc');
const PKG_SCRIPT = path.resolve(ASTRAFORGE_DIR, 'package-manager', 'astra_pkg.py');
const PKG_SANDBOX = path.join(os.tmpdir(), 'astraforge-pkg-workspace');

function ensureCompilerBuilt(): void {
  if (fs.existsSync(AFC_BIN)) return;
  const buildScript = path.resolve(ASTRAFORGE_DIR, 'scripts', 'build.sh');
  execFileSync('bash', [buildScript], { cwd: ROOT_DIR, stdio: 'inherit' });
}

function getAiClient(): GoogleGenAI {
  const apiKey = process.env.GEMINI_API_KEY;
  if (!apiKey) {
    throw new Error('GEMINI_API_KEY is not configured in Settings > Secrets.');
  }
  return new GoogleGenAI({
    apiKey,
    httpOptions: { headers: { 'User-Agent': 'aistudio-build' } },
  });
}

const AGENT_SYSTEM_INSTRUCTIONS: Record<string, string> = {
  architect:
    'You are Agent 1 (Chief Architect) of Arun-Atto-Lang (NEXT-GENERATION MULTI-LANGUAGE COMPILER ECOSYSTEM). You govern system architecture, module boundaries, Architecture Decision Records (ADRs), and task coordination across Agents 2-5. Be concise, technical, and honest about v0.1 implemented features vs future roadmap items.',
  'compiler-agent':
    'You are Agent 2 (Compiler Engineer) of Arun-Atto-Lang (NEXT-GENERATION MULTI-LANGUAGE COMPILER ECOSYSTEM). You own compiler/ and llvm-backend/ in C++20. Provide precise advice on lexing, recursive-descent parsing, AST design, static type checking, Astra IR, constant folding/DCE, and LLVM IR emission.',
  'runtime-agent':
    'You are Agent 3 (Runtime & Language Engineer) of Arun-Atto-Lang (NEXT-GENERATION MULTI-LANGUAGE COMPILER ECOSYSTEM). You own language/, runtime/, package-manager/, and interoperability/. Advise on Astra EBNF grammar, C arena allocation, Rust task pools, Astra Packages CLI, and C/Rust/JVM/Python/JS/.NET/Go ABI bridges.',
  'ide-agent':
    'You are Agent 4 (IDE & Developer Tools Engineer) of Arun-Atto-Lang (NEXT-GENERATION MULTI-LANGUAGE COMPILER ECOSYSTEM). You own ide/. Advise on Astra Studio web IDE UX, VS Code TextMate grammars, Language Server Protocol (LSP) diagnostics, and keeping IDE tooling decoupled from afc.',
  'qa-agent':
    'You are Agent 5 (QA, Security & DevOps Engineer) of Arun-Atto-Lang (NEXT-GENERATION MULTI-LANGUAGE COMPILER ECOSYSTEM). You own tests/, benchmarks/, scripts/, and .github/. Advise on automated compiler testing, FFI memory safety, CI/CD with CMake + Ninja, and reproducible builds.',
};

interface RepoNode {
  name: string;
  path: string;
  type: 'dir' | 'file';
  size?: number;
  language?: string;
  children?: RepoNode[];
}

function detectLanguage(fileName: string): string {
  const ext = path.extname(fileName).toLowerCase();
  switch (ext) {
    case '.cpp':
    case '.hpp':
      return 'C++';
    case '.c':
    case '.h':
      return 'C';
    case '.rs':
      return 'Rust';
    case '.py':
      return 'Python';
    case '.java':
      return 'Java';
    case '.ts':
    case '.tsx':
      return 'TypeScript';
    case '.cs':
      return 'C#';
    case '.go':
      return 'Go';
    case '.sh':
      return 'Shell';
    case '.astra':
      return 'Astra';
    case '.md':
      return 'Markdown';
    case '.json':
      return 'JSON';
    case '.yml':
    case '.yaml':
      return 'YAML';
    case '.ebnf':
      return 'EBNF';
    default:
      if (fileName === 'CMakeLists.txt') return 'CMake';
      return 'Text';
  }
}

function walkRepo(dir: string, relBase = ''): { tree: RepoNode[]; langBytes: Record<string, number> } {
  const langBytes: Record<string, number> = {};
  const entries = fs.readdirSync(dir, { withFileTypes: true }).sort((a, b) => {
    if (a.isDirectory() && !b.isDirectory()) return -1;
    if (!a.isDirectory() && b.isDirectory()) return 1;
    return a.name.localeCompare(b.name);
  });

  const tree: RepoNode[] = [];
  for (const entry of entries) {
    if (entry.name === 'build' || entry.name === '.git' || entry.name === '__pycache__') continue;
    const full = path.join(dir, entry.name);
    const rel = relBase ? `${relBase}/${entry.name}` : entry.name;
    if (entry.isDirectory()) {
      const sub = walkRepo(full, rel);
      for (const [k, v] of Object.entries(sub.langBytes)) {
        langBytes[k] = (langBytes[k] || 0) + v;
      }
      tree.push({
        name: entry.name,
        path: rel,
        type: 'dir',
        children: sub.tree,
      });
    } else {
      const stat = fs.statSync(full);
      const language = detectLanguage(entry.name);
      langBytes[language] = (langBytes[language] || 0) + stat.size;
      tree.push({
        name: entry.name,
        path: rel,
        type: 'file',
        size: stat.size,
        language,
      });
    }
  }
  return { tree, langBytes };
}

async function addDirToZip(zipFolder: JSZip, dir: string): Promise<void> {
  const entries = fs.readdirSync(dir, { withFileTypes: true });
  for (const entry of entries) {
    if (entry.name === 'build' || entry.name === '.git' || entry.name === '__pycache__') continue;
    const full = path.join(dir, entry.name);
    if (entry.isDirectory()) {
      const sub = zipFolder.folder(entry.name);
      if (sub) await addDirToZip(sub, full);
    } else {
      zipFolder.file(entry.name, fs.readFileSync(full));
    }
  }
}

async function startServer() {
  ensureCompilerBuilt();

  const app = express();
  app.use(express.json({ limit: '256kb' }));

  // 1. Compile & Execute Astra Source via C++20 afc binary
  app.post('/api/compile', async (req, res) => {
    const { code, targetTriple, optimize, execute } = req.body ?? {};
    if (typeof code !== 'string' || code.length === 0 || code.length > 32768) {
      res.status(400).json({ error: 'Source code must be a non-empty string under 32 KB.' });
      return;
    }

    const allowedTriple =
      targetTriple === 'aarch64-unknown-linux-gnu'
        ? 'aarch64-unknown-linux-gnu'
        : 'x86_64-unknown-linux-gnu';
    const optFlag = optimize === false ? '-O0' : '-O1';
    const shouldRun = execute !== false;

    const tmpDir = fs.mkdtempSync(path.join(os.tmpdir(), 'astra-compile-'));
    try {
      const srcPath = path.join(tmpDir, 'main.astra');
      fs.writeFileSync(srcPath, code, 'utf8');

      let afcStdout = '';
      try {
        const result = await execFileAsync(
          AFC_BIN,
          [srcPath, '--emit-json', '--target', allowedTriple, optFlag],
          { timeout: 5000, maxBuffer: 1024 * 1024 }
        );
        afcStdout = result.stdout;
      } catch (err: unknown) {
        const execErr = err as { stdout?: string; stderr?: string; message?: string };
        if (execErr.stdout && execErr.stdout.trim().startsWith('{')) {
          afcStdout = execErr.stdout;
        } else {
          res.status(500).json({ error: execErr.stderr || execErr.message || 'Compiler invocation failed' });
          return;
        }
      }

      const compiled = JSON.parse(afcStdout);
      let execution: {
        ran: boolean;
        stdout: string;
        stderr: string;
        exitCode: number | null;
        durationMs: number;
        backendNote: string;
      } = {
        ran: false,
        stdout: '',
        stderr: '',
        exitCode: null,
        durationMs: 0,
        backendNote: 'Native execution skipped or compilation failed.',
      };

      if (compiled.success && shouldRun && typeof compiled.cppSource === 'string') {
        const cppPath = path.join(tmpDir, 'main.cpp');
        const binPath = path.join(tmpDir, 'main_bin');
        fs.writeFileSync(cppPath, compiled.cppSource, 'utf8');

        const tStart = performance.now();
        await execFileAsync('g++', ['-std=c++20', optFlag === '-O0' ? '-O0' : '-O2', cppPath, '-o', binPath], {
          timeout: 8000,
        });

        try {
          const runRes = await execFileAsync(binPath, [], {
            timeout: 2000,
            maxBuffer: 64 * 1024,
          });
          execution = {
            ran: true,
            stdout: runRes.stdout,
            stderr: runRes.stderr,
            exitCode: 0,
            durationMs: Math.round((performance.now() - tStart) * 100) / 100,
            backendNote: 'LLVM IR emitted by afc; native binary lowered via C++20/g++ in container.',
          };
        } catch (runErr: unknown) {
          const rErr = runErr as { stdout?: string; stderr?: string; code?: number; killed?: boolean };
          execution = {
            ran: true,
            stdout: rErr.stdout || '',
            stderr: rErr.killed ? 'Execution timed out (2s limit)' : rErr.stderr || 'Runtime error',
            exitCode: typeof rErr.code === 'number' ? rErr.code : 1,
            durationMs: Math.round((performance.now() - tStart) * 100) / 100,
            backendNote: 'LLVM IR emitted by afc; native binary lowered via C++20/g++ in container.',
          };
        }
      }

      res.json({ ...compiled, execution });
    } catch (err: unknown) {
      const msg = err instanceof Error ? err.message : 'Compilation failed';
      res.status(500).json({ error: msg });
    } finally {
      fs.rmSync(tmpDir, { recursive: true, force: true });
    }
  });

  // 2. Repository Tree & Language Breakdown
  app.get('/api/repo/tree', (_req, res) => {
    try {
      const { tree, langBytes } = walkRepo(ASTRAFORGE_DIR);
      res.json({ tree, langBytes });
    } catch (err: unknown) {
      res.status(500).json({ error: err instanceof Error ? err.message : 'Failed to inspect repository' });
    }
  });

  // 3. Repository File Reader (strict path confinement)
  app.get('/api/repo/file', (req, res) => {
    const relPath = req.query.path;
    if (typeof relPath !== 'string' || relPath.length === 0) {
      res.status(400).json({ error: 'Missing path query parameter' });
      return;
    }
    const resolved = path.resolve(ASTRAFORGE_DIR, relPath);
    if (!resolved.startsWith(ASTRAFORGE_DIR + path.sep) || !fs.existsSync(resolved) || fs.statSync(resolved).isDirectory()) {
      res.status(404).json({ error: 'File not found inside Arun-Atto-Lang repository' });
      return;
    }
    const content = fs.readFileSync(resolved, 'utf8');
    res.json({ path: relPath, language: detectLanguage(path.basename(resolved)), content });
  });

  // 4. Download Entire Arun-Atto-Lang Starter Repository as .zip
  app.get('/api/repo/download', async (_req, res) => {
    try {
      const zip = new JSZip();
      const rootFolder = zip.folder('Arun-Atto-Lang');
      if (rootFolder) {
        await addDirToZip(rootFolder, ASTRAFORGE_DIR);
      }
      const buffer = await zip.generateAsync({ type: 'nodebuffer', compression: 'DEFLATE' });
      res.setHeader('Content-Type', 'application/zip');
      res.setHeader('Content-Disposition', 'attachment; filename="Arun-Atto-Lang-v0.1.0.zip"');
      res.send(buffer);
    } catch (err: unknown) {
      res.status(500).json({ error: err instanceof Error ? err.message : 'Failed to generate zip archive' });
    }
  });

  // 5. Run Automated Compiler Test Suite
  app.post('/api/tests/run', async (_req, res) => {
    try {
      const testScript = path.resolve(ASTRAFORGE_DIR, 'tests', 'compiler_tests.sh');
      const { stdout, stderr } = await execFileAsync('bash', [testScript], {
        cwd: ROOT_DIR,
        timeout: 15000,
      });
      res.json({ passed: true, output: stdout, stderr });
    } catch (err: unknown) {
      const e = err as { stdout?: string; stderr?: string; message?: string };
      res.json({ passed: false, output: e.stdout || '', stderr: e.stderr || e.message || 'Tests failed' });
    }
  });

  // 6. Execute Astra Packages CLI (astra_pkg.py) safely
  app.post('/api/pkg', async (req, res) => {
    const { command, arg } = req.body ?? {};
    const allowedCmds = new Set(['new', 'build', 'run', 'test', 'add', 'remove', 'update', 'clean', 'doctor', 'version']);
    if (typeof command !== 'string' || !allowedCmds.has(command)) {
      res.status(400).json({ error: 'Unsupported package command.' });
      return;
    }

    fs.mkdirSync(PKG_SANDBOX, { recursive: true });
    // Ensure a default project exists unless running `new` or `doctor`
    const defaultProjDir = path.join(PKG_SANDBOX, 'myproject');
    if (!fs.existsSync(defaultProjDir) && command !== 'new' && command !== 'doctor' && command !== 'version') {
      await execFileAsync('python3', [PKG_SCRIPT, '--workdir', PKG_SANDBOX, 'new', 'myproject'], { timeout: 5000 });
    }

    const activeProj = fs.existsSync(defaultProjDir) ? defaultProjDir : PKG_SANDBOX;
    const cliArgs: string[] = [PKG_SCRIPT];

    if (command === 'version') {
      cliArgs.push('--version');
    } else if (command === 'new') {
      const name = typeof arg === 'string' && /^[a-zA-Z0-9_-]{1,32}$/.test(arg.trim()) ? arg.trim() : 'myproject';
      const targetDir = path.join(PKG_SANDBOX, name);
      if (fs.existsSync(targetDir)) {
        fs.rmSync(targetDir, { recursive: true, force: true });
      }
      cliArgs.push('--workdir', PKG_SANDBOX, 'new', name);
    } else if (command === 'add' || command === 'remove') {
      const pkgName = typeof arg === 'string' ? arg.trim() : '';
      if (!/^[a-zA-Z0-9_/-]{1,48}$/.test(pkgName)) {
        res.status(400).json({ error: 'Invalid package identifier.' });
        return;
      }
      cliArgs.push('--workdir', activeProj, command, pkgName);
    } else {
      cliArgs.push('--workdir', activeProj, command);
    }

    try {
      const { stdout, stderr } = await execFileAsync('python3', cliArgs, { timeout: 10000 });
      const manifestPath = path.join(activeProj, 'astra.toml');
      const lockPath = path.join(activeProj, 'astra.lock');
      res.json({
        ok: true,
        stdout,
        stderr,
        manifest: fs.existsSync(manifestPath) ? fs.readFileSync(manifestPath, 'utf8') : '',
        lockfile: fs.existsSync(lockPath) ? fs.readFileSync(lockPath, 'utf8') : '',
      });
    } catch (err: unknown) {
      const e = err as { stdout?: string; stderr?: string; message?: string };
      res.json({
        ok: false,
        stdout: e.stdout || '',
        stderr: e.stderr || e.message || 'Package command failed',
        manifest: fs.existsSync(path.join(activeProj, 'astra.toml'))
          ? fs.readFileSync(path.join(activeProj, 'astra.toml'), 'utf8')
          : '',
        lockfile: fs.existsSync(path.join(activeProj, 'astra.lock'))
          ? fs.readFileSync(path.join(activeProj, 'astra.lock'), 'utf8')
          : '',
      });
    }
  });

  // 7. Five-Agent Gemini API Assistant Endpoint
  app.post('/api/agent', async (req, res) => {
    const { agentId, prompt, codeContext, diagnosticsContext } = req.body ?? {};
    if (typeof agentId !== 'string' || !AGENT_SYSTEM_INSTRUCTIONS[agentId]) {
      res.status(400).json({ error: 'Unknown agent ID.' });
      return;
    }
    if (typeof prompt !== 'string' || prompt.trim().length === 0 || prompt.length > 4000) {
      res.status(400).json({ error: 'Prompt must be a non-empty string under 4000 characters.' });
      return;
    }

    try {
      const ai = getAiClient();
      const contextParts: string[] = [prompt.trim()];
      if (typeof codeContext === 'string' && codeContext.trim().length > 0) {
        contextParts.push(`\nCurrent Astra source in Astra Studio:\n\`\`\`astra\n${codeContext.slice(0, 4000)}\n\`\`\``);
      }
      if (Array.isArray(diagnosticsContext) && diagnosticsContext.length > 0) {
        contextParts.push(`\nCurrent compiler diagnostics:\n${JSON.stringify(diagnosticsContext.slice(0, 10))}`);
      }

      const interaction = await ai.interactions.create({
        model: 'gemini-4-hydrogen',
        input: contextParts.join('\n'),
        system_instruction: AGENT_SYSTEM_INSTRUCTIONS[agentId],
        store: false,
      });

      res.json({
        agentId,
        reply: interaction.output_text ?? 'No response text returned.',
      });
    } catch (err: unknown) {
      const message = err instanceof Error ? err.message : 'Gemini agent request failed';
      const status = message.includes('GEMINI_API_KEY') ? 400 : 500;
      res.status(status).json({ error: message });
    }
  });

  if (process.env.NODE_ENV !== 'production') {
    const { createServer: createViteServer } = await import('vite');
    const vite = await createViteServer({
      server: { middlewareMode: true },
      appType: 'spa',
    });
    app.use(vite.middlewares);
  } else {
    const distPath = path.resolve(ROOT_DIR, 'dist');
    app.use(express.static(distPath));
    app.get('*', (_req, res) => {
      res.sendFile(path.join(distPath, 'index.html'));
    });
  }

  app.listen(3000, '0.0.0.0', () => {
    console.log('Arun-Atto-Lang server listening on http://0.0.0.0:3000');
  });
}

startServer().catch((err) => {
  console.error('Failed to start Arun-Atto-Lang server:', err);
  process.exit(1);
});
