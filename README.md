# Ascension Logs Desktop

A small desktop app for **[ascensionlogs.gg](https://ascensionlogs.gg/)** on **Windows** and **Linux**.

It opens the site in its own window, finds your WoW combat logs on disk, zips them, and uploads them while you stay logged in—no copying paths into the browser by hand.

> **Note:** Side project from a friendly dev who plays the game—not the official ascensionlogs.gg site or team. Feedback and PRs are welcome.

---

## What it does

- Browse rankings, reports, and your account on ascensionlogs.gg
- Find combat logs from your Ascension / WoW install automatically (when possible)
- Bundle one log or **all logs from the same day** into a zip
- Upload using your **existing site login** (cookies stay in the app)
- On the upload page, use a built-in **log picker** when the desktop bridge is active

macOS is not supported for this app. You can still use ascensionlogs.gg in any normal browser on Mac.

---

## Get the app

### Download (easiest)

1. Open **[Releases](releases)** on this repo’s GitHub page.
2. Pick the file for your system:
   - **Linux AppImage (easiest):** `AscensionLogs-x86_64.AppImage` — `chmod +x` and run; works on most distros
   - **Linux .deb (Ubuntu/Debian):** `ascensionlogs_*_amd64.deb` — `sudo apt install ./ascensionlogs_*_amd64.deb` then launch **Ascension Logs** from your app menu
   - **Linux archive:** `AscensionLogs-linux64.tar.gz` — extract and run `./AscensionLogs`
   - **Windows:** `AscensionLogs-win64.zip` — extract and run `AscensionLogs.exe`
3. **AppImage tip:** [AppImageLauncher](https://github.com/TheAssassin/AppImageLauncher) can add it to your app menu automatically.

### Build from source

You need **CMake**, a C++ compiler, and (on Linux) common dev libraries. The first build downloads Chromium Embedded Framework (CEF), so it can take a while.

**Linux**

```bash
git clone https://github.com/RosemyneH/ascensionlogs-cef.git
cd ascensionlogs-cef
bash scripts/fetch-cef.sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/Release/AscensionLogs
```

**Windows (PowerShell)**

```powershell
git clone https://github.com/RosemyneH/ascensionlogs-cef.git
cd ascensionlogs-cef
.\scripts\fetch-cef.ps1
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
.\build\Release\AscensionLogs.exe
```

More detail: **[Wiki → Setup](https://github.com/RosemyneH/ascensionlogs-cef/wiki/Setup)**

---

## How to use it

### 1. Turn on combat logging in-game

In WoW / Ascension:

1. Enable **Advanced Combat Logging** in the combat log settings.
2. Use `/combatlog` when you want logging on for a pull.

Logs are usually saved under a `Logs` folder inside your game directory as `WoWCombatLog-*.txt`.

### 2. Log in on the site

Open the app and sign in on ascensionlogs.gg like you would in Chrome. Your session is kept for uploads.

### 3. Upload logs

**From the website**

- Go to **[Upload](https://ascensionlogs.gg/upload)** in the app.
- If the desktop helper loaded, you’ll see a panel to pick logs from disk, bundle by day, and upload.

**From the browser console** (on ascensionlogs.gg inside the app)

```javascript
await window.ascensionLogs.listLogs();
await window.ascensionLogs.prepareLog({ paths: ["..."], bundleDay: "2026-05-27" });
await window.ascensionLogs.uploadPrepared({ zipPath: "...", title: "My raid night" });
```

API details: **[Wiki → Desktop API](https://github.com/RosemyneH/ascensionlogs-cef/wiki/Desktop-API)**

### 4. If logs aren’t found

The app looks for common install locations (Windows paths, Linux Lutris / Project Ascension layouts). You can point it at your game folder:

```javascript
await window.ascensionLogs.setGameRoot({ path: "/path/to/your/game" });
```

Settings are stored locally, for example:

- **Linux:** `~/.config/ascensionlogs/settings.json`
- **Windows:** `%APPDATA%\ascensionlogs\settings.json`

---

## Screenshots

Add PNG or JPG files under [`docs/screenshots/`](docs/screenshots/) to show up here.

| Main window | Upload helper |
|-------------|----------------|
| ![Ascension Logs home — ascensionlogs.gg in the app window](docs/screenshots/main-window.png) | ![Upload page with desktop log picker](docs/screenshots/upload-picker.png) |

| Log list (console) | Same-day bundle |
|--------------------|-----------------|
| ![Example of listing logs via the desktop bridge](docs/screenshots/log-list.png) | ![Example of bundling logs from one raid day](docs/screenshots/bundle-day.png) |

Until those images exist, this section will show broken image links on GitHub—that’s expected. See [CONTRIBUTING.md](CONTRIBUTING.md) if you want to add screenshots.

---

## Project layout (quick map)

| Path | What it is |
|------|------------|
| `src/` | App code (browser shell, log discovery, upload) |
| `resources/` | JavaScript bridge injected into ascensionlogs.gg |
| `scripts/` | Download CEF for local builds |
| `wiki/` | Wiki source (publish with `scripts/sync-wiki.sh`) |
| `docs/screenshots/` | Images for this README |
| `.github/workflows/` | CI builds and release packages |

---

## License

This project is licensed under the [MIT License](LICENSE). Third-party libraries (including CEF and miniz) have their own licenses in `third_party/`.

---

## Documentation

Full guides live on the **[GitHub Wiki](https://github.com/RosemyneH/ascensionlogs-cef/wiki)** ([Setup](https://github.com/RosemyneH/ascensionlogs-cef/wiki/Setup), [Desktop API](https://github.com/RosemyneH/ascensionlogs-cef/wiki/Desktop-API)).

Wiki pages are edited in the [`wiki/`](wiki/) folder and published with `bash scripts/sync-wiki.sh` (enable Wikis in repo settings first).

## Got feedback?

- [Contributing](CONTRIBUTING.md) — bugs, ideas, pull requests
- [Code of Conduct](CODE_OF_CONDUCT.md) — be decent to each other
- [Security](SECURITY.md) — report serious issues privately
