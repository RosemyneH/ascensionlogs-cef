#include "util/single_instance.h"

#include <cstring>

namespace ascensionlogs {

bool SingleInstance::IsCefSubprocess(int argc, char** argv) {
  for (int i = 1; i < argc; ++i) {
    if (std::strncmp(argv[i], "--type=", 7) == 0) {
      return true;
    }
  }
  return false;
}

void SingleInstance::PrepareFreshInstance() {}

void SingleInstance::SetBrowserMainPid(int) {}

void SingleInstance::InstallSignalHandlers() {}

void SingleInstance::Shutdown() {}

}  // namespace ascensionlogs
