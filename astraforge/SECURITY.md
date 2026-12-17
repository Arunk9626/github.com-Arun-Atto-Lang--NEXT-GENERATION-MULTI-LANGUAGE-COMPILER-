# Security Policy

## Reporting Vulnerabilities
Report suspected compiler, runtime, FFI boundary, or package-manager vulnerabilities privately to the maintainers before public disclosure.

## Hardening Rules
- Never execute untrusted `.astra` compiler outputs without sandboxed resource limits in hosted environments.
- Validate all package names, file paths, and lockfile SHA-256 digests in `astra_pkg.py`.
- Keep API credentials exclusively in server-side environment variables (`GEMINI_API_KEY`).
