(function () {
  if (window.ascensionLogs) {
    return;
  }

  function callNative(method, payload) {
    return new Promise(function (resolve, reject) {
      if (typeof ascensionLogsQuery !== "function") {
        reject(new Error("Native bridge unavailable"));
        return;
      }
      const request = method + ":" + JSON.stringify(payload || {});
      window.ascensionLogsQuery({
        request: request,
        persistent: false,
        onSuccess: function (response) {
          try {
            resolve(JSON.parse(response));
          } catch (e) {
            resolve({ ok: false, error: response });
          }
        },
        onFailure: function (code, msg) {
          reject(new Error(msg || "Native call failed: " + code));
        },
      });
    });
  }

  window.ascensionLogs = {
    getInstallInfo: function () {
      return callNative("getInstallInfo", {});
    },
    listLogs: function () {
      return callNative("listLogs", {});
    },
    prepareLog: function (options) {
      return callNative("prepareLog", options || {});
    },
    uploadPrepared: function (options) {
      return callNative("uploadPrepared", options || {});
    },
    openUploadPage: function () {
      window.location.href = "https://ascensionlogs.gg/upload";
      return callNative("openUploadPage", {});
    },
    setGameRoot: function (options) {
      return callNative("setGameRoot", options || {});
    },
    skimLog: function (options) {
      return callNative("skimLog", options || {});
    },
    readZipBlob: function (options) {
      return callNative("readZipBlob", options || {});
    },
  };
})();
