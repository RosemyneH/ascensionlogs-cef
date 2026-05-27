# Setup

Build and run Ascension Logs Desktop on your machine.

## Build (Linux)

```bash
bash scripts/fetch-cef.sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/Release/AscensionLogs
```

## Build (Windows)

```powershell
.\scripts\fetch-cef.ps1
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
.\build\Release\AscensionLogs.exe
```

The first build downloads Chromium Embedded Framework (CEF) and can take a while.

## Combat logs

1. Enable **Advanced Combat Logging** in-game.
2. Use `/combatlog` when you want logging on for a pull.
3. Upload from the app’s upload page, or use `window.ascensionLogs` in the browser console on ascensionlogs.gg.

Logs are usually `WoWCombatLog-*.txt` under a `Logs` folder in your game directory.

## Settings file

Upload URL and game paths can be configured in:

| OS | Path |
|----|------|
| Linux | `~/.config/ascensionlogs/settings.json` |
| Windows | `%APPDATA%\ascensionlogs\settings.json` |

Default upload URL: `https://ascensionlogs.gg/api/upload`

## Upload API

See [Desktop API](Desktop-API) for the JavaScript bridge and POST contract.
