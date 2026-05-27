# Security Policy

If you find a security problem in Ascension Logs Desktop, please tell me **privately** so I can fix it before details spread.

**Please do not** open a public GitHub issue for security vulnerabilities.

## What to report

Examples that matter:

- Ways to run arbitrary code on someone’s machine through the app or injected scripts
- Upload or network paths that leak session cookies or tokens to the wrong host
- Unsafe file path handling (reading or writing outside intended folders)
- Bundled dependencies with known critical CVEs that affect how this app uses them

Everyday bugs (crashes, UI glitches, wrong log path) belong in a normal [issue](issues)—not here.

## How to report

**Best option:** [GitHub Security Advisories](security/advisories/new)  
*(Private; only I see it until you and I agree to publish.)*

**Also fine:** Message me on GitHub (profile → contact, if you have it enabled) with subject **“Security: ascensionlogs-cef”**.

Please include:

1. Short summary of the issue
2. Steps to reproduce
3. Impact (what an attacker could do)
4. Your environment (OS, app version or commit)
5. Optional: proof-of-concept or patch idea

I’ll try to acknowledge within **7 days** and keep you posted on progress.

## What I’ll do

- Confirm the problem and scope
- Fix it (often on a private branch first)
- Ship a patched release or document a workaround
- Credit you in the advisory if you want (or stay anonymous—your call)

## Safe harbor

I won’t pursue legal action against researchers who:

- Act in good faith
- Avoid privacy violations, data destruction, or service disruption
- Give me reasonable time to fix things before public disclosure

## Supported versions

| Version | Supported |
|---------|-----------|
| Latest [release](releases) | Yes |
| Older releases | Best effort |
| `master` branch | Where fixes land first |
