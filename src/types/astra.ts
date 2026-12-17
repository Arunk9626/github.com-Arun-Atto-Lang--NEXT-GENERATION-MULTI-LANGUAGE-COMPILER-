export interface CompilerDiagnostic {
  stage: 'lexer' | 'parser' | 'semantic';
  severity: 'error' | 'warning';
  line: number;
  column: number;
  message: string;
}

export interface TokenItem {
  kind: string;
  lexeme: string;
  line: number;
  column: number;
}

export interface AstNode {
  node?: string;
  name?: string;
  type?: string;
  returnType?: string;
  line?: number;
  value?: string | number | boolean;
  op?: string;
  callee?: string;
  target?: string;
  structName?: string;
  field?: string;
  params?: Array<{ name: string; type: string }>;
  fields?: Array<{ name: string; type?: string; value?: AstNode }>;
  statements?: AstNode[];
  body?: AstNode;
  initializer?: AstNode;
  condition?: AstNode;
  then?: AstNode;
  else?: AstNode;
  left?: AstNode;
  right?: AstNode;
  operand?: AstNode;
  expr?: AstNode;
  object?: AstNode;
  args?: AstNode[];
  structs?: AstNode[];
  functions?: AstNode[];
}

export interface CompileResult {
  success: boolean;
  targetTriple: string;
  timingsUs: {
    lexer: number;
    parser: number;
    semantic: number;
    codegen: number;
    total: number;
  };
  diagnostics: CompilerDiagnostic[];
  tokens: TokenItem[];
  ast: AstNode;
  astraIR: string;
  unoptimizedAstraIR: string;
  optimization: {
    enabled: boolean;
    instructionsBefore: number;
    instructionsAfter: number;
    constantsFolded: number;
    deadInstructionsRemoved: number;
  };
  llvmIR: string;
  cppSource: string;
  execution: {
    ran: boolean;
    stdout: string;
    stderr: string;
    exitCode: number | null;
    durationMs: number;
    backendNote: string;
  };
}

export interface RepoNode {
  name: string;
  path: string;
  type: 'dir' | 'file';
  size?: number;
  language?: string;
  children?: RepoNode[];
}

export type AgentId = 'architect' | 'compiler-agent' | 'runtime-agent' | 'ide-agent' | 'qa-agent';

export interface AgentProfile {
  id: AgentId;
  number: string;
  title: string;
  branch: string;
  ownedPaths: string[];
  responsibilities: string[];
  primaryTech: string;
}
