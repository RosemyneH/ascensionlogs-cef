(function () {
  const PANEL_ID = "ascension-logs-desktop-picker";
  const skimCache = Object.create(null);
  const MAX_AUTO_ATTACH = 24 * 1024 * 1024;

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

  function basename(path) {
    const parts = path.split(/[/\\]/);
    return parts[parts.length - 1] || path;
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
      ".floating{position:fixed;top:72px;right:16px;width:360px;max-height:70vh;overflow:auto;z-index:99999}" +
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
      " .log-row{position:relative;display:flex;align-items:flex-start;gap:8px;padding:4px 0}" +
      "#" +
      PANEL_ID +
      " .log-row label{display:flex;align-items:flex-start;gap:8px;cursor:pointer;flex:1}" +
      "#" +
      PANEL_ID +
      " label span.meta{color:#a6adc8;font-size:11px}" +
      "#" +
      PANEL_ID +
      " .actions{display:flex;flex-wrap:wrap;gap:8px;margin-top:12px;align-items:center}" +
      "#" +
      PANEL_ID +
      " button{background:#45475a;color:#cdd6f4;border:none;border-radius:6px;" +
      "padding:8px 12px;cursor:pointer;font-size:12px;display:inline-flex;align-items:center;gap:6px}" +
      "#" +
      PANEL_ID +
      " button.primary{background:#cba6f7;color:#11111b;font-weight:600}" +
      "#" +
      PANEL_ID +
      " button:disabled{opacity:.5;cursor:not-allowed}" +
      "#" +
      PANEL_ID +
      " .spinner{width:14px;height:14px;border:2px solid rgba(17,17,27,.25);" +
      "border-top-color:#11111b;border-radius:50%;animation:alog-spin .7s linear infinite}" +
      "#" +
      PANEL_ID +
      " button .spinner{border-top-color:#cdd6f4}" +
      "@keyframes alog-spin{to{transform:rotate(360deg)}}" +
      "#" +
      PANEL_ID +
      " .status{margin-top:8px;font-size:12px;color:#a6e3a1;min-height:1.2em}" +
      "#" +
      PANEL_ID +
      " .err{color:#f38ba8}" +
      "#" +
      PANEL_ID +
      " .zip-list{margin-top:10px}" +
      "#" +
      PANEL_ID +
      " .zip-item{display:flex;align-items:center;justify-content:space-between;gap:8px;" +
      "background:#11111b;border:1px solid #45475a;border-radius:6px;padding:8px 10px;margin-top:6px}" +
      "#" +
      PANEL_ID +
      " .zip-item.attached{border-color:#a6e3a1}" +
      "#" +
      PANEL_ID +
      " .tooltip{position:absolute;left:0;bottom:calc(100% + 6px);z-index:100000;" +
      "min-width:220px;max-width:320px;background:#11111b;border:1px solid #89b4fa;" +
      "border-radius:8px;padding:10px;font-size:11px;line-height:1.45;color:#cdd6f4;" +
      "box-shadow:0 6px 20px rgba(0,0,0,.5);pointer-events:none;opacity:0;transition:opacity .15s}" +
      "#" +
      PANEL_ID +
      " .log-row:hover .tooltip{opacity:1}" +
      "#" +
      PANEL_ID +
      " .tooltip strong{color:#cba6f7;display:block;margin-bottom:4px}" +
      "#" +
      PANEL_ID +
      " input.path{width:100%;box-sizing:border-box;margin:6px 0;padding:6px 8px;" +
      "background:#11111b;border:1px solid #45475a;border-radius:6px;color:#cdd6f4}" +
      ".ascension-drop-highlight{outline:2px solid #a6e3a1!important;outline-offset:2px}";
    document.head.appendChild(style);
  }

  function setButtonBusy(btn, busy, label) {
    btn.disabled = busy;
    btn.innerHTML = "";
    if (busy) {
      btn.appendChild(el("span", { className: "spinner" }));
      btn.appendChild(document.createTextNode(label || "Working…"));
    } else {
      btn.textContent = label;
    }
  }

  function scrapeUploadMeta() {
    const meta = {};
    document.querySelectorAll("input, select, textarea").forEach(function (node) {
      if (!node.name || node.type === "file" || node.type === "hidden") return;
      if (node.value) meta[node.name] = node.value;
    });
    return meta;
  }

  function maybeFillTitle(day) {
    if (!day) return;
    document.querySelectorAll("input, select, textarea").forEach(function (node) {
      if (!node.name || node.type === "file" || node.type === "hidden") return;
      if (node.name === "title" && !node.value) {
        node.value = day;
        node.dispatchEvent(new Event("input", { bubbles: true }));
        node.dispatchEvent(new Event("change", { bubbles: true }));
      }
    });
  }

  function getFileInput() {
    return document.querySelector('input[type="file"][accept*=".txt"]');
  }

  function getDropZone() {
    const input = getFileInput();
    if (!input) return null;
    return input.closest('div[style*="dashed"]') || input.parentElement;
  }

  function highlightDropZone(on) {
    const zone = getDropZone();
    if (!zone) return;
    zone.classList.toggle("ascension-drop-highlight", !!on);
  }

  function base64ToUint8Array(base64) {
    const binary = atob(base64);
    const bytes = new Uint8Array(binary.length);
    for (let i = 0; i < binary.length; i++) bytes[i] = binary.charCodeAt(i);
    return bytes;
  }

  async function attachZipToUploadForm(zipEntry) {
    const input = getFileInput();
    if (!input) {
      return { ok: false, error: "Upload file input not found" };
    }

    if (zipEntry.bytes > MAX_AUTO_ATTACH) {
      highlightDropZone(true);
      return { ok: false, tooLarge: true, error: "Zip too large to auto-attach — drag it into the box below" };
    }

    const blob = await ascensionLogs.readZipBlob({ zipPath: zipEntry.path });
    if (!blob.ok) {
      if (blob.tooLarge) highlightDropZone(true);
      return blob;
    }

    const bytes = base64ToUint8Array(blob.base64);
    const file = new File([bytes], blob.filename || zipEntry.name, {
      type: "application/zip",
    });
    const dt = new DataTransfer();
    dt.items.add(file);
    input.files = dt.files;
    input.dispatchEvent(new Event("input", { bubbles: true }));
    input.dispatchEvent(new Event("change", { bubbles: true }));

    const zone = getDropZone();
    if (zone) {
      try {
        const dropDt = new DataTransfer();
        dropDt.items.add(file);
        zone.dispatchEvent(
          new DragEvent("drop", { bubbles: true, cancelable: true, dataTransfer: dropDt })
        );
        zone.dispatchEvent(new DragEvent("dragover", { bubbles: true, cancelable: true }));
      } catch (e) {
        /* drag simulation optional */
      }
      highlightDropZone(true);
      setTimeout(function () {
        highlightDropZone(false);
      }, 2500);
    }

    return { ok: true };
  }

  function formatSkimTooltip(skim) {
    const bosses =
      skim.bosses && skim.bosses.length
        ? skim.bosses.slice(0, 8).join(", ") + (skim.bosses.length > 8 ? "…" : "")
        : "None detected";
    const players =
      skim.players && skim.players.length
        ? skim.players.slice(0, 12).join(", ") + (skim.players.length > 12 ? "…" : "")
        : "Scanning…";
    return (
      "<strong>Log summary</strong>" +
      "Day: " +
      (skim.day || "?") +
      "<br>Zone: " +
      (skim.zone || "?") +
      "<br>Bosses: " +
      bosses +
      "<br>Players: " +
      players
    );
  }

  function attachLogTooltip(row, path) {
    const tip = el("div", { className: "tooltip", html: "<strong>Log summary</strong>Loading…" });
    row.appendChild(tip);

    row.addEventListener("mouseenter", function () {
      if (skimCache[path]) {
        tip.innerHTML = formatSkimTooltip(skimCache[path]);
        return;
      }
      ascensionLogs
        .skimLog({ path: path })
        .then(function (skim) {
          if (skim.ok) {
            skimCache[path] = skim;
            tip.innerHTML = formatSkimTooltip(skim);
          } else {
            tip.innerHTML = "<strong>Log summary</strong>" + (skim.error || "Could not read log");
          }
        })
        .catch(function () {
          tip.innerHTML = "<strong>Log summary</strong>Unavailable";
        });
    });
  }

  function mountPanel() {
    const existing = document.getElementById(PANEL_ID);
    if (existing) existing.remove();

    const panel = el("div", { id: PANEL_ID });
    const fileInput = getFileInput();
    if (fileInput) {
      const dropZone = getDropZone();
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
    return Array.from(root.querySelectorAll('input[type="checkbox"][data-path]:checked')).map(
      function (b) {
        return b.getAttribute("data-path");
      }
    );
  }

  function renderZipList(container, zips, status) {
    container.innerHTML = "";
    if (!zips.length) return;
    container.appendChild(el("div", { className: "day", text: "Prepared zips" }));
    zips.forEach(function (z) {
      const item = el("div", { className: "zip-item" + (z.attached ? " attached" : "") });
      item.appendChild(
        el("span", {
          html:
            "📦 " +
            z.name +
            ' <span class="meta">(' +
            formatBytes(z.bytes) +
            ")</span>" +
            (z.attached ? ' <span class="meta">· in upload box</span>' : ""),
        })
      );
      item.appendChild(el("span", { className: "meta", text: basename(z.path) }));
      container.appendChild(item);
    });
    if (zips.some(function (z) {
      return z.attached;
    })) {
      status.textContent = "Zip attached to the upload form below.";
      status.className = "status";
    }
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

    if (info.needsSetup || (!info.found && !info.validated)) {
      panel.appendChild(
        el("p", {
          className: "muted err",
          text: info.message || "Could not find Ascension.exe. Enter your game folder.",
        })
      );
      const input = el("input", {
        className: "path",
        type: "text",
        placeholder: "Paste folder containing Ascension.exe",
        value: info.gameRoot || "",
      });
      panel.appendChild(input);
      const saveBtn = el("button", { className: "primary", text: "Save game folder" });
      const status = el("div", { className: "status" });
      saveBtn.onclick = async function () {
        setButtonBusy(saveBtn, true, "Saving…");
        const r = await ascensionLogs.setGameRoot({ gameRoot: input.value.trim() });
        if (!r.ok) {
          status.textContent = r.error || "Save failed";
          status.className = "status err";
          setButtonBusy(saveBtn, false, "Save game folder");
          return;
        }
        await renderPanel();
      };
      panel.appendChild(el("div", { className: "actions" }, [saveBtn]));
      panel.appendChild(status);
      return;
    }

    panel.appendChild(
      el("p", {
        className: "muted",
        text: info.gameRoot
          ? "Install: " + info.gameRoot
          : "Select logs, zip them, and they will be placed in the upload box below.",
      })
    );

    const list = await ascensionLogs.listLogs();
    const listRoot = el("div");
    const zips = [];

    if (!list.ok) {
      panel.appendChild(
        el("p", { className: "muted", text: list.error || "No combat logs found yet." })
      );
    } else if (!list.groups || !list.groups.length) {
      panel.appendChild(
        el("p", {
          className: "muted",
          text: "No WoWCombatLog .txt files in Logs/ yet.",
        })
      );
    } else {
      list.groups.forEach(function (group) {
        listRoot.appendChild(el("div", { className: "day", text: group.day }));
        group.files.forEach(function (file, idx) {
          const name = basename(file.path);
          const id = "alog-" + group.day + "-" + idx;
          const row = el("div", { className: "log-row" });
          const cb = el("input", { type: "checkbox", id: id, "data-path": file.path });
          if (idx === 0) cb.checked = true;
          row.appendChild(
            el("label", { for: id }, [
              cb,
              el("span", {
                html: name + ' <span class="meta">(' + formatBytes(file.size) + ")</span>",
              }),
            ])
          );
          attachLogTooltip(row, file.path);
          listRoot.appendChild(row);
        });
      });
      panel.appendChild(listRoot);
    }

    const status = el("div", { className: "status" });
    const zipListEl = el("div", { className: "zip-list" });
    const zipBtn = el("button", { className: "primary", text: "Zip selected" });
    const bundleBtn = el("button", { text: "Zip whole day" });
    const uploadBtn = el("button", { text: "Upload zip (native)" });

    async function onZipDone(r, busyBtn, otherBtn, busyLabel) {
      setButtonBusy(busyBtn, false, busyBtn === zipBtn ? "Zip selected" : "Zip whole day");
      otherBtn.disabled = false;
      if (!r.ok) {
        status.textContent = r.error || "Zip failed";
        status.className = "status err";
        return;
      }
      const entry = {
        path: r.zipPath,
        name: r.zipName || basename(r.zipPath),
        bytes: r.bytes || 0,
        attached: false,
      };
      zips.push(entry);
      renderZipList(zipListEl, zips, status);

      const day = entry.name.match(/(\d{4}-\d{2}-\d{2})/);
      if (day) maybeFillTitle(day[1]);

      status.textContent = "Zipping done — attaching to upload form…";
      status.className = "status";
      const attach = await attachZipToUploadForm(entry);
      if (attach.ok) {
        entry.attached = true;
        renderZipList(zipListEl, zips, status);
      } else {
        status.textContent = attach.error || "Zip ready — drag into the box below";
        status.className = attach.tooLarge ? "status err" : "status";
        renderZipList(zipListEl, zips, status);
      }
    }

    zipBtn.onclick = async function () {
      const paths = selectedPaths(panel);
      if (!paths.length) {
        status.textContent = "Select at least one log.";
        status.className = "status err";
        return;
      }
      setButtonBusy(zipBtn, true, "Zipping…");
      bundleBtn.disabled = true;
      const r = await ascensionLogs.prepareLog({ paths: paths, bundleMode: "custom" });
      await onZipDone(r, zipBtn, bundleBtn);
    };

    bundleBtn.onclick = async function () {
      const paths = selectedPaths(panel);
      if (!paths.length) {
        status.textContent = "Select a log from the day to bundle.";
        status.className = "status err";
        return;
      }
      setButtonBusy(bundleBtn, true, "Zipping…");
      zipBtn.disabled = true;
      const r = await ascensionLogs.prepareLog({ paths: [paths[0]], bundleDay: true });
      await onZipDone(r, bundleBtn, zipBtn);
    };

    uploadBtn.onclick = async function () {
      const last = zips[zips.length - 1];
      if (!last) {
        status.textContent = "Zip logs first.";
        status.className = "status err";
        return;
      }
      const meta = scrapeUploadMeta();
      if (!meta.title) {
        status.textContent = "Set title on the form above (or zip again to auto-fill).";
        status.className = "status err";
        return;
      }
      setButtonBusy(uploadBtn, true, "Uploading…");
      const r = await ascensionLogs.uploadPrepared(Object.assign({ zipPath: last.path }, meta));
      setButtonBusy(uploadBtn, false, "Upload zip (native)");
      if (!r.ok) {
        status.textContent = r.error || "Upload failed";
        status.className = "status err";
        return;
      }
      status.textContent = "Upload sent (HTTP " + (r.httpCode || "?") + ")";
      status.className = "status";
    };

    panel.appendChild(el("div", { className: "actions" }, [zipBtn, bundleBtn, uploadBtn]));
    panel.appendChild(zipListEl);
    panel.appendChild(status);
  }

  function boot() {
    if (!isUploadPage()) {
      const existing = document.getElementById(PANEL_ID);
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
