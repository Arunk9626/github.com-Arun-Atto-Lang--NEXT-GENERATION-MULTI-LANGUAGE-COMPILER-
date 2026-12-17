import React, { useMemo, useRef } from 'react';

type TokenStyle =
  | 'plain'
  | 'comment'
  | 'string'
  | 'number'
  | 'keyword'
  | 'type'
  | 'function'
  | 'operator'
  | 'punctuation'
  | 'identifier'
  | 'macro';

interface HighlightSpan {
  text: string;
  style: TokenStyle;
}

const KEYWORDS = new Set([
  'fn', 'let', 'const', 'return', 'if', 'else', 'while', 'for', 'in', 'struct',
  'class', 'enum', 'trait', 'interface', 'impl', 'mod', 'pub', 'use', 'import',
  'export', 'from', 'as', 'def', 'async', 'await', 'namespace', 'using', 'package',
  'func', 'match', 'switch', 'case', 'default', 'break', 'continue', 'try', 'catch',
  'throw', 'throws', 'new', 'static', 'public', 'private', 'protected', 'virtual',
  'override', 'final', 'auto', 'template', 'typename', 'unsafe', 'extern', 'mut',
  'ref', 'type', 'var', 'val', 'true', 'false', 'null', 'nullptr', 'None', 'True',
  'False', 'self', 'this', 'super', 'sizeof', 'inline', 'constexpr', 'noexcept',
  'echo', 'fi', 'then', 'do', 'done', 'set',
]);

const BUILTIN_TYPES = new Set([
  'int', 'float', 'bool', 'string', 'void', 'str', 'char', 'byte', 'double',
  'long', 'short', 'unsigned', 'signed', 'i8', 'i16', 'i32', 'i64', 'u8', 'u16',
  'u32', 'u64', 'isize', 'usize', 'f32', 'f64', 'size_t', 'int64_t', 'uint8_t',
  'uint64_t', 'std', 'String', 'Vec', 'Option', 'Result', 'Promise', 'Path',
  'Arena', 'Box', 'Arc', 'Mutex', 'Condvar',
]);

const BUILTIN_FUNCTIONS = new Set([
  'print', 'println', 'printf', 'fprintf', 'main', 'malloc', 'free', 'memset',
  'len', 'range', 'enumerate', 'isinstance', 'getattr', 'setattr',
]);

const STYLE_CLASSES: Record<TokenStyle, string> = {
  plain: 'text-slate-200',
  comment: 'text-[#6A9955] italic',
  string: 'text-[#CE9178]',
  number: 'text-[#B5CEA8]',
  keyword: 'text-[#C586C0] font-medium',
  type: 'text-[#4EC9B0]',
  function: 'text-[#DCDCAA]',
  operator: 'text-[#569CD6]',
  punctuation: 'text-[#CBD5E1]',
  identifier: 'text-[#9CDCFE]',
  macro: 'text-[#C586C0]',
};

function tokenizeCodeLines(code: string, language: string): HighlightSpan[][] {
  const lines = code.split('\n');
  const hashCommentLang =
    language === 'Python' ||
    language === 'Shell' ||
    language === 'CMake' ||
    language === 'YAML' ||
    language === 'Text';

  const result: HighlightSpan[][] = [];
  let inBlockComment = false;

  for (const line of lines) {
    const spans: HighlightSpan[] = [];
    let i = 0;
    const n = line.length;

    const pushSpan = (text: string, style: TokenStyle) => {
      if (!text) return;
      const last = spans[spans.length - 1];
      if (last && last.style === style) {
        last.text += text;
      } else {
        spans.push({ text, style });
      }
    };

    while (i < n) {
      if (inBlockComment) {
        const endIdx = line.indexOf('*/', i);
        if (endIdx === -1) {
          pushSpan(line.slice(i), 'comment');
          i = n;
        } else {
          pushSpan(line.slice(i, endIdx + 2), 'comment');
          i = endIdx + 2;
          inBlockComment = false;
        }
        continue;
      }

      const ch = line[i];
      const next = i + 1 < n ? line[i + 1] : '';

      // Whitespace
      if (ch === ' ' || ch === '\t' || ch === '\r') {
        let j = i + 1;
        while (j < n && (line[j] === ' ' || line[j] === '\t' || line[j] === '\r')) j++;
        pushSpan(line.slice(i, j), 'plain');
        i = j;
        continue;
      }

      // Line comments // or #
      if ((ch === '/' && next === '/') || (hashCommentLang && ch === '#')) {
        pushSpan(line.slice(i), 'comment');
        break;
      }

      // Block comment /* ... */
      if (ch === '/' && next === '*') {
        const endIdx = line.indexOf('*/', i + 2);
        if (endIdx === -1) {
          pushSpan(line.slice(i), 'comment');
          inBlockComment = true;
          break;
        } else {
          pushSpan(line.slice(i, endIdx + 2), 'comment');
          i = endIdx + 2;
          continue;
        }
      }

      // Preprocessor directives / Rust attributes (#include, #pragma, #[repr(C)])
      if (ch === '#' && !hashCommentLang) {
        let j = i + 1;
        while (j < n && /[a-zA-Z0-9_]/.test(line[j])) j++;
        pushSpan(line.slice(i, j), 'macro');
        i = j;
        continue;
      }

      // Strings ("...", '...', `...`)
      if (ch === '"' || ch === "'" || ch === '`') {
        const quote = ch;
        let j = i + 1;
        while (j < n) {
          if (line[j] === '\\') {
            j += 2;
            continue;
          }
          if (line[j] === quote) {
            j++;
            break;
          }
          j++;
        }
        pushSpan(line.slice(i, j), 'string');
        i = j;
        continue;
      }

      // Numbers (hex, float, int)
      if (/[0-9]/.test(ch)) {
        let j = i + 1;
        if (ch === '0' && (next === 'x' || next === 'X')) {
          j += 1;
          while (j < n && /[0-9a-fA-F_]/.test(line[j])) j++;
        } else {
          while (j < n && /[0-9._]/.test(line[j])) j++;
        }
        pushSpan(line.slice(i, j), 'number');
        i = j;
        continue;
      }

      // Identifiers, keywords, types, functions
      if (/[a-zA-Z_]/.test(ch)) {
        let j = i + 1;
        while (j < n && /[a-zA-Z0-9_]/.test(line[j])) j++;
        const word = line.slice(i, j);

        // Look ahead past whitespace for '(' to detect function calls/declarations
        let k = j;
        while (k < n && line[k] === ' ') k++;
        const followedByParen = k < n && line[k] === '(';

        let style: TokenStyle = 'identifier';
        if (KEYWORDS.has(word)) {
          style = 'keyword';
        } else if (BUILTIN_TYPES.has(word)) {
          style = 'type';
        } else if (BUILTIN_FUNCTIONS.has(word) || followedByParen) {
          style = 'function';
        } else if (/^[A-Z][a-zA-Z0-9_]*$/.test(word)) {
          // PascalCase custom struct / class / enum types (except ALL_CAPS constants)
          style = /^[A-Z0-9_]+$/.test(word) ? 'identifier' : 'type';
        }
        pushSpan(word, style);
        i = j;
        continue;
      }

      // Multi-char operators
      const twoChar = line.slice(i, i + 2);
      if (
        twoChar === '->' ||
        twoChar === '=>' ||
        twoChar === '::' ||
        twoChar === '==' ||
        twoChar === '!=' ||
        twoChar === '<=' ||
        twoChar === '>=' ||
        twoChar === '&&' ||
        twoChar === '||'
      ) {
        pushSpan(twoChar, 'operator');
        i += 2;
        continue;
      }

      // Single-char operators
      if ('+-*/%=!<>?:&|'.includes(ch)) {
        pushSpan(ch, 'operator');
        i++;
        continue;
      }

      // Brackets & punctuation
      if ('{}()[];,.'.includes(ch)) {
        pushSpan(ch, 'punctuation');
        i++;
        continue;
      }

      pushSpan(ch, 'plain');
      i++;
    }

    result.push(spans);
  }

  return result;
}

interface SyntaxCodeEditorProps {
  value: string;
  onChange?: (next: string) => void;
  onRunShortcut?: () => void;
  language?: string;
  readOnly?: boolean;
  errorLines?: Set<number>;
  ariaLabel?: string;
}

export default function SyntaxCodeEditor({
  value,
  onChange,
  onRunShortcut,
  language = 'Astra',
  readOnly = false,
  errorLines,
  ariaLabel = 'Source Code Editor',
}: SyntaxCodeEditorProps) {
  const textareaRef = useRef<HTMLTextAreaElement>(null);

  const tokenizedLines = useMemo(() => tokenizeCodeLines(value, language), [value, language]);

  const handleKeyDown = (e: React.KeyboardEvent<HTMLTextAreaElement>) => {
    if (readOnly || !onChange) return;

    if ((e.metaKey || e.ctrlKey) && e.key === 'Enter') {
      e.preventDefault();
      onRunShortcut?.();
      return;
    }

    if (e.key === 'Tab') {
      e.preventDefault();
      const el = e.currentTarget;
      const start = el.selectionStart;
      const end = el.selectionEnd;
      const updated = value.slice(0, start) + '    ' + value.slice(end);
      onChange(updated);
      requestAnimationFrame(() => {
        if (textareaRef.current) {
          textareaRef.current.selectionStart = textareaRef.current.selectionEnd = start + 4;
        }
      });
    }
  };

  return (
    <div className="flex flex-1 overflow-auto bg-[#0B0F17]">
      {/* Line Numbers Gutter */}
      <div
        aria-hidden="true"
        className="sticky left-0 z-10 select-none border-r border-[#1E293B] bg-[#0E131D] px-3 py-4 text-right font-mono text-[13px] leading-6 text-slate-500 tabular-nums"
      >
        {tokenizedLines.map((_, idx) => {
          const ln = idx + 1;
          const hasErr = Boolean(errorLines?.has(ln));
          return (
            <div key={ln} className={hasErr ? 'text-red-400 font-semibold' : ''}>
              {ln}
            </div>
          );
        })}
      </div>

      {/* Synchronized Highlight + Input Stack */}
      <div className="relative grid flex-1 min-w-0">
        {/* Highlighted Visual Layer */}
        <pre
          aria-hidden="true"
          className="col-start-1 row-start-1 m-0 min-h-full min-w-full p-4 font-mono text-[13px] leading-6 whitespace-pre pointer-events-none select-none"
          style={{ tabSize: 4 }}
        >
          {tokenizedLines.map((spans, lineIdx) => {
            const ln = lineIdx + 1;
            const hasErr = Boolean(errorLines?.has(ln));
            return (
              <div
                key={lineIdx}
                className={hasErr ? 'bg-red-500/15 -mx-4 px-4 rounded-xs' : undefined}
              >
                {spans.length === 0 ? (
                  '\u200B'
                ) : (
                  spans.map((sp, spIdx) => (
                    <span key={spIdx} className={STYLE_CLASSES[sp.style]}>
                      {sp.text}
                    </span>
                  ))
                )}
              </div>
            );
          })}
        </pre>

        {/* Interactive Textarea Layer (transparent text, crisp visible caret) */}
        {!readOnly && (
          <textarea
            ref={textareaRef}
            aria-label={ariaLabel}
            wrap="off"
            spellCheck={false}
            autoCapitalize="off"
            autoComplete="off"
            autoCorrect="off"
            value={value}
            onChange={(e) => onChange?.(e.target.value)}
            onKeyDown={handleKeyDown}
            className="code-editor col-start-1 row-start-1 m-0 h-full w-full resize-none overflow-hidden bg-transparent p-4 font-mono text-[13px] leading-6 text-transparent caret-sky-300 selection:bg-sky-500/30 focus:outline-none whitespace-pre"
            style={{ tabSize: 4 }}
          />
        )}
      </div>
    </div>
  );
}
