# Desktop API

The desktop client exposes `window.ascensionLogs` on `https://ascensionlogs.gg` pages.

Uploads are **ZIP archives** sent with a native **multipart POST**—not by automating the website file picker.

## JavaScript API

```javascript
window.ascensionLogs.getInstallInfo()
window.ascensionLogs.listLogs()
window.ascensionLogs.prepareLog({ paths, bundleDay, bundleMode })
window.ascensionLogs.uploadPrepared({ zipPath, title })
window.ascensionLogs.openUploadPage()
window.ascensionLogs.setGameRoot({ path })
```

Example:

```javascript
const logs = await window.ascensionLogs.listLogs();
const prep = await window.ascensionLogs.prepareLog({
  paths: [logs.files[0].path],
  bundleDay: "2026-05-27",
});
await window.ascensionLogs.uploadPrepared({
  zipPath: prep.zipPath,
  title: "Raid night",
});
```

## Upload contract (v1)

| Item | Default |
|------|---------|
| Method | `POST` `multipart/form-data` |
| URL | `https://ascensionlogs.gg/api/upload` (configurable in settings) |
| File field name | `file` (configurable) |
| Body | One `.zip` with raw `WoWCombatLog*.txt` files plus `metadata.json` |
| Auth | Session cookies from logging in inside the app |

## Live logging (future)

If ascensionlogs.gg adds live endpoints, the client could grow bridge methods without changing the CEF shell:

```
POST /api/v1/reports/live/start
POST /api/v1/reports/live/chunk
POST /api/v1/reports/live/finish
```

Possible bridge names: `startLiveSession`, `appendChunk`, etc.
