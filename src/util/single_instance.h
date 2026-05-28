#pragma once

namespace ascensionlogs {

class SingleInstance {
 public:
  static bool IsCefSubprocess(int argc, char** argv);

  // Kills other AscensionLogs instances and clears stale profile locks.
  static void PrepareFreshInstance();

  static void SetBrowserMainPid(int pid);
  static void InstallSignalHandlers();
  static void Shutdown();
};

}  // namespace ascensionlogs
