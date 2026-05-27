# Contributing

Thanks for taking a look. This is a one-person side project, but help is genuinely appreciated—you don’t need to be a C++ expert. Clear bug reports, docs, and screenshots all count.

## Ways to help

- Report bugs or confusing behavior
- Suggest features (especially upload flow and log discovery)
- Send a pull request for a fix or doc tweak
- Add screenshots to `docs/screenshots/` for the [README](README.md)
- Try a build on Windows or Linux and say what broke

## Before you start

1. Read the [README](README.md) so you know what the app is for.
2. Skim the [Wiki Setup guide](https://github.com/RosemyneH/ascensionlogs-cef/wiki/Setup) if you plan to build locally.
3. Follow the [Code of Conduct](CODE_OF_CONDUCT.md).

## Reporting a bug

Open a **[GitHub Issue](issues/new)** and include:

| What to include | Why it helps |
|-----------------|--------------|
| What you expected | So I know the goal |
| What actually happened | The real problem |
| Steps to reproduce | 1, 2, 3… in order |
| OS and version | e.g. Windows 11, Ubuntu 24.04 |
| App version | Release tag or git commit |
| Screenshots or short screen recording | Optional but very helpful |

**Please don’t** paste full combat logs or account passwords in public issues.

## Suggesting a feature

Open an issue with:

- A short title
- The problem you’re trying to solve (user story style is fine)
- How you’d like it to work, if you have an idea

I may close or defer ideas that need official ascensionlogs.gg API changes—that’s normal for a third-party client.

## Pull requests

1. **Fork** the repo and create a branch from `master` (e.g. `fix/upload-error-message`).
2. **Keep the change focused**—one bug fix or one feature per PR when possible.
3. **Test** on Windows or Linux if your change touches how the app runs.
4. **Open a PR** with:
   - What changed and why
   - How you tested it
   - Screenshots for UI or README changes
5. I’ll review when I can and might ask for small edits—that’s normal.

### Build checklist (for code changes)

**Linux**

```bash
bash scripts/fetch-cef.sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/Release/AscensionLogs
```

**Windows**

```powershell
.\scripts\fetch-cef.ps1
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

CI runs on push and pull requests via GitHub Actions (see `.github/workflows/ci.yml`).

### Code style

- Match the existing style in the file you edit.
- Keep changes small and readable.
- Don’t commit build output, CEF binaries, or personal `settings.json` files.

## Screenshots for the README

Place images in `docs/screenshots/` with these names (or update the README table):

| File | Suggested content |
|------|-------------------|
| `main-window.png` | App open on ascensionlogs.gg home or rankings |
| `upload-picker.png` | Upload page with the desktop log picker visible |
| `log-list.png` | Optional: devtools/console showing `listLogs()` |
| `bundle-day.png` | Optional: same-day bundle or upload success |

Use PNG or JPG, reasonable file size (under ~1 MB each if you can).

## Wiki docs

Setup and API docs live in [`wiki/`](wiki/). After changing them, publish to GitHub:

```bash
bash scripts/sync-wiki.sh
```

## Questions

Not sure if something should be an issue or a PR? Open an issue and ask—I’m happy to point you the right way.
