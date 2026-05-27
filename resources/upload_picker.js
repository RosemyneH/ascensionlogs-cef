(function () {
  const PANEL_ID = "ascension-logs-desktop-picker";

  function isUploadPage() {
    return /\/upload\/?$/.test(window.location.pathname);
  }

  function waitForBridge() {
    return new Promise(function (resolve, reject) {
      let tries = 0;
      const t = setInterval(function () {
        if (window.ascensionLogs) {
          clearInterval(t);
          resolve();
        } else if (++tries > 80) {
          clearInterval(t);
          reject(new Error("Desktop bridge not ready"));
        }
      }, 100);
    });
  }

  function waitForDropZone() {
    return new Promise(function (resolve, reject) {
      let tries = 0;
      const t = setInterval(function () {
        const input = document.querySelector('input[type="file"][accept*=".txt"]');
        if (input) {
          clearInterval(t);
          resolve(input);
        } else if (++tries > 75) {
          clearInterval(t);
          reject(new Error("Upload form not ready"));
        }
      }, 200);
    });
  }

  function formatBytes(n) {
    if (n < 1024) return n + " B";
    if (n < 1024 * 1024) return (n / 1024).toFixed(1) + " KB";
    return (n / (1024 * 1024)).toFixed(1) + " MB";
  }

  function el(tag, props, children) {
    const node = document.createElement(tag);
    if (props) {
      Object.keys(props).forEach(function (k) {
        if (k === "className") node.className = props[k];
        else if (k === "text") node.textContent = props[k];
        else if (k === "html") node.innerHTML = props.html;
        else if (k === "style") node.setAttribute("style", props[k]);
        else node.setAttribute(k, props[k]);
      });
    }
    (children || []).forEach(function (c) {
      if (typeof c === "string") node.appendChild(document.createTextNode(c));
      else if (c) node.appendChild(c);
    });
    return node;
  }

  function injectStyles() {
    if (document.getElementById("ascension-logs-picker-style")) return;
    const style = document.createElement("style");
    style.id = "ascension-logs-picker-style";
    style.textContent =
      "#" +
      PANEL_ID +
      "{background:#1e1e2e;border:1px solid #89b4fa;border-radius:10px;padding:14px;" +
      "font-family:Inter,system-ui,sans-serif;font-size:13px;color:#cdd6f4;" +
      "box-shadow:0 4px 24px rgba(0,0,0,.35);margin-bottom:16px}" +
      "#" +
      PANEL_ID +
      ".floating{position:fixed;top:72px;right:16px;width:340px;max-height:70vh;overflow:auto;z-index:99999}" +
      "#" +
      PANEL_ID +
      " h3{margin:0 0 8px;font-size:14px;font-weight:600;color:#cba6f7}" +
      "#" +
      PANEL_ID +
      " .muted{color:#a6adc8;font-size:12px;margin-bottom:10px;line-height:1.4}" +
      "#" +
      PANEL_ID +
      " .day{margin:10px 0 4px;font-weight:600;color:#89b4fa;font-size:12px}" +
      "#" +
      PANEL_ID +
      " label{display:flex;align-items:flex-start;gap:8px;padding:4px 0;cursor:pointer}" +
      "#" +
      PANEL_ID +
      " label span.meta{color:#a6adc8;font-size:11px}" +
      "#" +
      PANEL_ID +
      " .actions{display:flex;flex-wrap:wrap;gap:8px;margin-top:12px}" +
      "#" +
      PANEL_ID +
      " button{background:#45475a;color:#cdd6f4;border:none;border-radius:6px;" +
      "padding:8px 12px;cursor:pointer;font-size:12px}" +
      "#" +
      PANEL_ID +
      " button.primary{background:#cba6f7;color:#11111b;font-weight:600}" +
      "#" +
      PANEL_ID +
      " button:disabled{opacity:.5;cursor:not-allowed}" +
      "#" +
      PANEL_ID +
      " .status{margin-top:8px;font-size:12px;color:#a6e3a1;min-height:1.2em}" +
      "#" +
      PANEL_ID +
      " .err{color:#f38ba8}" +
      "#" +
      PANEL_ID +
      " input.path{width:100%;box-sizing:border-box;margin:6px 0;padding:6px 8px;" +
      "background:#11111b;border:1px solid #45475a;border-radius:6px;color:#cdd6f4}";
    document.head.appendChild(style);
  }

  function scrapeUploadMeta() {
    const meta = {};
    document.querySelectorAll("input, select, textarea").forEach(function (el) {
      if (!el.name || el.type === "file" || el.type === "hidden") return;
      if (el.value) meta[el.name] = el.value;
    });
    return meta;
  }

  function mountPanel() {
    const existing = document.getElementById(PANEL_ID);
    if (existing) existing.remove();

    const panel = el("div", { id: PANEL_ID });
    const fileInput = document.querySelector('input[type="file"][accept*=".txt"]');
    if (fileInput) {
      const dropZone =
        fileInput.closest('div[style*="dashed"]') ||
        fileInput.closest("div")?.parentElement;
      if (dropZone && dropZone.parentNode) {
        dropZone.parentNode.insertBefore(panel, dropZone);
      } else {
        panel.className = "floating";
        document.body.appendChild(panel);
      }
    } else {
      panel.className = "floating";
      document.body.appendChild(panel);
    }
    return panel;
  }

  function selectedPaths(root) {
    const boxes = root.querySelectorAll('input[type="checkbox"][data-path]:checked');
    return Array.from(boxes).map(function (b) {
      return b.getAttribute("data-path");
    });
  }

  async function renderPanel() {
    if (!isUploadPage()) return;
    injectStyles();

    let panel;
    try {
      await waitForDropZone();
      panel = mountPanel();
    } catch (e) {
      panel = mountPanel();
    }

    panel.innerHTML = "";
    panel.appendChild(el("h3", { text: "Desktop log picker" }));
    panel.appendChild(
      el("p", { className: "muted", text: "Loading combat logs from your Ascension install…" })
    );

    await waitForBridge();
    const info = await ascensionLogs.getInstallInfo();

    panel.innerHTML = "";
    panel.appendChild(el("h3", { text: "Desktop log picker" }));

    if (!info.validated && info.gameRoot) {
      panel.appendChild(
        el("p", {
          className: "muted err",
          text:
            "Ascension.exe is not in: " +
            info.gameRoot +
            ". Use the path below (Steam ascension-live folder).",
        })
      );
    }

    if (info.needsSetup || (!info.found && !info.validated)) {
      panel.appendChild(
        el("p", {
          className: "muted err",
          text:
            info.message ||
            "Could not find Ascension.exe with Logs/CombatLogs. Enter your game folder.",
        })
      );
      const input = el("input", {
        className: "path",
        type: "text",
        placeholder:
          "~/.local/share/Steam/steamapps/compatdata/.../ascension-live",
        value: info.gameRoot || "",
      });
      panel.appendChild(input);
      const saveBtn = el("button", { className: "primary", text: "Save game folder" });
      saveBtn.onclick = async function () {
        saveBtn.disabled = true;
        const r = await ascensionLogs.setGameRoot({ gameRoot: input.value.trim() });
        const status = panel.querySelector(".status");
        if (!r.ok) {
          status.textContent = r.error || "Save failed";
          status.className = "status err";
          saveBtn.disabled = false;
          return;
        }
        await renderPanel();
      };
      panel.appendChild(el("div", { className: "actions" }, [saveBtn]));
      panel.appendChild(el("div", { className: "status" }));
      return;
    }

    panel.appendChild(
      el("p", {
        className: "muted",
        text: info.gameRoot
          ? "Install: " + info.gameRoot
          : "Select logs below, then zip and upload (uses the form title/guild above).",
      })
    );

    const list = await ascensionLogs.listLogs();
    const listRoot = el("div");

    if (!list.ok) {
      panel.appendChild(
        el("p", {
          className: "muted",
          text: list.error || "No combat logs yet — play a match with logging enabled.",
        })
      );
    } else if (!list.groups || !list.groups.length) {
      panel.appendChild(
        el("p", {
          className: "muted",
          text: "No log files in Logs/CombatLogs yet. Play on this install to create them.",
        })
      );
    } else {
      list.groups.forEach(function (group) {
        listRoot.appendChild(el("div", { className: "day", text: group.day }));
        group.files.forEach(function (file, idx) {
          const name = file.path.split("/").pop() || file.path;
          const id = "alog-" + group.day + "-" + idx;
          const cb = el("input", { type: "checkbox", id: id, "data-path": file.path });
          if (idx === 0) cb.checked = true;
          listRoot.appendChild(
            el("label", { for: id }, [
              cb,
              el("span", {
                html: name + ' <span class="meta">(' + formatBytes(file.size) + ")</span>",
              }),
            ])
          );
        });
      });
      panel.appendChild(listRoot);
    }

    const status = el("div", { className: "status" });
    const zipBtn = el("button", { className: "primary", text: "Zip selected" });
    const bundleBtn = el("button", { text: "Zip whole day" });
    const uploadBtn = el("button", { text: "Upload zip" });
    let lastZip = null;

    zipBtn.onclick = async function () {
      const paths = selectedPaths(panel);
      if (!paths.length) {
        status.textContent = "Select at least one log.";
        status.className = "status err";
        return;
      }
      zipBtn.disabled = bundleBtn.disabled = true;
      status.textContent = "Zipping…";
      status.className = "status";
      const r = await ascensionLogs.prepareLog({ paths: paths, bundleMode: "custom" });
      zipBtn.disabled = bundleBtn.disabled = false;
      if (!r.ok) {
        status.textContent = r.error || "Zip failed";
        status.className = "status err";
        return;
      }
      lastZip = r.zipPath;
      status.textContent = "Ready: " + (r.bytes ? formatBytes(r.bytes) : "zip created");
      status.className = "status";
    };

    bundleBtn.onclick = async function () {
      const paths = selectedPaths(panel);
      if (!paths.length) {
        status.textContent = "Select a log from the day to bundle.";
        status.className = "status err";
        return;
      }
      zipBtn.disabled = bundleBtn.disabled = true;
      status.textContent = "Bundling day…";
      const r = await ascensionLogs.prepareLog({
        paths: [paths[0]],
        bundleDay: true,
      });
      zipBtn.disabled = bundleBtn.disabled = false;
      if (!r.ok) {
        status.textContent = r.error || "Bundle failed";
        status.className = "status err";
        return;
      }
      lastZip = r.zipPath;
      status.textContent = "Day bundle ready (" + formatBytes(r.bytes || 0) + ")";
      status.className = "status";
    };

    uploadBtn.onclick = async function () {
      if (!lastZip) {
        status.textContent = "Zip logs first.";
        status.className = "status err";
        return;
      }
      const meta = scrapeUploadMeta();
      if (!meta.title) {
        status.textContent = "Set title (and guild) on the upload form above first.";
        status.className = "status err";
        return;
      }
      uploadBtn.disabled = true;
      status.textContent = "Uploading…";
      status.className = "status";
      const payload = Object.assign({ zipPath: lastZip }, meta);
      const r = await ascensionLogs.uploadPrepared(payload);
      uploadBtn.disabled = false;
      if (!r.ok) {
        status.textContent = r.error || "Upload failed";
        status.className = "status err";
        return;
      }
      status.textContent = "Upload sent (HTTP " + (r.httpCode || "?") + ")";
      status.className = "status";
    };

    panel.appendChild(el("div", { className: "actions" }, [zipBtn, bundleBtn, uploadBtn]));
    panel.appendChild(status);
  }

  function boot() {
    const existing = document.getElementById(PANEL_ID);
    if (!isUploadPage()) {
      if (existing) existing.remove();
      return;
    }
    renderPanel().catch(function (e) {
      console.warn("[AscensionLogs desktop]", e);
    });
  }

  function installRouteHooks() {
    if (window.__ascensionUploadPickerHooks) return;
    window.__ascensionUploadPickerHooks = true;

    let lastPath = location.pathname;
    setInterval(function () {
      if (location.pathname !== lastPath) {
        lastPath = location.pathname;
        boot();
      }
    }, 400);

    const wrap = function (fn) {
      return function () {
        const ret = fn.apply(this, arguments);
        boot();
        return ret;
      };
    };
    history.pushState = wrap(history.pushState);
    history.replaceState = wrap(history.replaceState);
    window.addEventListener("popstate", boot);
  }

  installRouteHooks();
  boot();
})();
