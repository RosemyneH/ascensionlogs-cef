#include "util/single_instance.h"

#include "util/paths.h"

#include "include/cef_app.h"

#include <cctype>
#include <chrono>
#include <csignal>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <thread>
#include <unistd.h>
#include <unordered_map>
#include <vector>

namespace ascensionlogs {
namespace {

namespace fs = std::filesystem;

volatile sig_atomic_t g_signal_count = 0;
pid_t g_browser_main_pid = 0;

using ChildMap = std::unordered_map<pid_t, std::vector<pid_t>>;

bool ProcessAlive(pid_t pid) { return pid > 0 && kill(pid, 0) == 0; }

bool IsAscensionLogsProcess(pid_t pid) {
  const std::string exe_link = "/proc/" + std::to_string(pid) + "/exe";
  std::error_code ec;
  const auto target = fs::read_symlink(exe_link, ec);
  if (ec) {
    return false;
  }
  return target.filename().string().find("AscensionLogs") != std::string::npos;
}

std::optional<pid_t> ReadProcessPpid(pid_t pid) {
  const std::string stat_path = "/proc/" + std::to_string(pid) + "/stat";
  std::ifstream in(stat_path);
  if (!in) {
    return std::nullopt;
  }
  std::string line;
  std::getline(in, line);
  const auto end = line.rfind(')');
  if (end == std::string::npos) {
    return std::nullopt;
  }
  std::istringstream fields(line.substr(end + 2));
  char state = 0;
  pid_t ppid = 0;
  fields >> state >> ppid;
  if (!fields) {
    return std::nullopt;
  }
  return ppid;
}

ChildMap BuildChildMap() {
  ChildMap children;
  std::error_code ec;
  for (const auto& entry : fs::directory_iterator("/proc", ec)) {
    if (ec || !entry.is_directory()) {
      continue;
    }
    const auto name = entry.path().filename().string();
    if (name.empty() || !std::isdigit(static_cast<unsigned char>(name[0]))) {
      continue;
    }
    char* end = nullptr;
    const long value = std::strtol(name.c_str(), &end, 10);
    if (end == name.c_str() || *end != '\0' || value <= 0) {
      continue;
    }
    const pid_t pid = static_cast<pid_t>(value);
    if (const auto ppid = ReadProcessPpid(pid)) {
      children[*ppid].push_back(pid);
    }
  }
  return children;
}

void TerminateProcess(pid_t pid) {
  if (!ProcessAlive(pid)) {
    return;
  }
  kill(pid, SIGTERM);
  for (int i = 0; i < 30 && ProcessAlive(pid); ++i) {
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
  }
  if (ProcessAlive(pid)) {
    kill(pid, SIGKILL);
  }
}

void KillTreePostOrder(pid_t pid,
                       const ChildMap& children,
                       pid_t keep,
                       std::vector<pid_t>& order) {
  if (pid == keep) {
    return;
  }
  const auto it = children.find(pid);
  if (it != children.end()) {
    for (const pid_t child : it->second) {
      KillTreePostOrder(child, children, keep, order);
    }
  }
  order.push_back(pid);
}

void KillDescendants(pid_t root, pid_t keep) {
  const ChildMap children = BuildChildMap();
  std::vector<pid_t> order;
  const auto it = children.find(root);
  if (it == children.end()) {
    return;
  }
  for (const pid_t child : it->second) {
    KillTreePostOrder(child, children, keep, order);
  }
  for (const pid_t pid : order) {
    if (pid != keep) {
      TerminateProcess(pid);
    }
  }
}

void KillAllAscensionLogsExcept(pid_t keep) {
  for (int pass = 0; pass < 5; ++pass) {
    std::vector<pid_t> victims;
    std::error_code ec;
    for (const auto& entry : fs::directory_iterator("/proc", ec)) {
      if (ec || !entry.is_directory()) {
        continue;
      }
      const auto name = entry.path().filename().string();
      if (name.empty() || !std::isdigit(static_cast<unsigned char>(name[0]))) {
        continue;
      }
      char* end = nullptr;
      const long value = std::strtol(name.c_str(), &end, 10);
      if (end == name.c_str() || *end != '\0' || value <= 0) {
        continue;
      }
      const pid_t pid = static_cast<pid_t>(value);
      if (pid == keep || !IsAscensionLogsProcess(pid)) {
        continue;
      }
      victims.push_back(pid);
    }
    if (victims.empty()) {
      break;
    }
    for (const pid_t pid : victims) {
      TerminateProcess(pid);
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
  }
  if (keep > 0) {
    KillDescendants(keep, keep);
  }
}

void CleanupChromiumSingleton(const fs::path& profile) {
  const auto socket_link = profile / "SingletonSocket";
  std::error_code ec;
  if (fs::is_symlink(socket_link, ec)) {
    const auto target = fs::read_symlink(socket_link, ec);
    if (!ec) {
      fs::remove(target, ec);
      fs::remove(target.parent_path(), ec);
    }
  }
  for (const char* name : {"SingletonLock", "SingletonCookie", "SingletonSocket"}) {
    fs::remove(profile / name, ec);
  }
}

void HandleShutdownSignal(int sig) {
  g_signal_count = static_cast<sig_atomic_t>(g_signal_count + 1);
  if (g_signal_count > 1) {
  const pid_t root = g_browser_main_pid > 0 ? g_browser_main_pid : getpid();
    KillDescendants(root, 0);
    KillAllAscensionLogsExcept(0);
    _exit(128 + sig);
  }
  CefQuitMessageLoop();
}

}  // namespace

bool SingleInstance::IsCefSubprocess(int argc, char** argv) {
  for (int i = 1; i < argc; ++i) {
    if (std::strncmp(argv[i], "--type=", 7) == 0) {
      return true;
    }
  }
  return false;
}

void SingleInstance::PrepareFreshInstance() {
  const auto profile = paths::CefUserDataPath();
  std::error_code ec;
  fs::create_directories(profile, ec);
  KillAllAscensionLogsExcept(getpid());
  CleanupChromiumSingleton(profile);
}

void SingleInstance::SetBrowserMainPid(int pid) {
  g_browser_main_pid = static_cast<pid_t>(pid);
}

void SingleInstance::InstallSignalHandlers() {
  g_browser_main_pid = getpid();
  struct sigaction action {};
  action.sa_handler = HandleShutdownSignal;
  sigemptyset(&action.sa_mask);
  action.sa_flags = SA_RESTART;
  sigaction(SIGINT, &action, nullptr);
  sigaction(SIGTERM, &action, nullptr);
  setpgid(0, 0);
}

void SingleInstance::Shutdown() {
  const pid_t root = g_browser_main_pid > 0 ? g_browser_main_pid : getpid();
  KillDescendants(root, root);
  KillAllAscensionLogsExcept(0);
}

}  // namespace ascensionlogs
