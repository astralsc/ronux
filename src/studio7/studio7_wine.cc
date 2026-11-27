#include "studio7/studio7_wine.h"

#include <fcntl.h>
#include <signal.h>
#include <sys/wait.h>
#include <unistd.h>

#include <algorithm>
#include <array>
#include <cerrno>
#include <cstring>
#include <filesystem>
#include <string>
#include <vector>

namespace ronux::studio7 {
namespace {

bool Executable(const std::filesystem::path& path) {
  std::error_code error;
  if (!std::filesystem::is_regular_file(path, error) || error) return false;
  return access(path.c_str(), X_OK) == 0;
}

std::filesystem::path FindInPath(std::string_view name) {
  const char* path = std::getenv("PATH");
  if (path == nullptr) return {};
  std::string search(path);
  std::size_t begin = 0;
  while (begin <= search.size()) {
    const std::size_t end = search.find(':', begin);
    const std::string directory = search.substr(
        begin, end == std::string::npos ? std::string::npos : end - begin);
    const std::filesystem::path candidate =
        (directory.empty() ? std::filesystem::path(".")
                           : std::filesystem::path(directory)) /
        std::string(name);
    if (Executable(candidate)) return candidate;
    if (end == std::string::npos) break;
    begin = end + 1;
  }
  return {};
}

std::vector<std::filesystem::path> ProtonInstallations(
    const runtime::Environment& environment) {
  std::vector<std::filesystem::path> found;
  std::vector<std::filesystem::path> roots;
  const std::string steam = environment.GetOr("RONUX_STUDIO_STEAM", "");
  if (!steam.empty()) roots.emplace_back(steam);
  const std::string proton_directory =
      environment.GetOr("PROTON_DIR", "");
  if (!proton_directory.empty()) {
    roots.emplace_back(std::filesystem::path(proton_directory).parent_path());
  }
  roots.emplace_back(environment.GetOr("HOME", "/") +
                     std::string("/.steam/steam/steamapps/common"));
  roots.emplace_back(environment.GetOr("HOME", "/") +
                     std::string("/.local/share/Steam/steamapps/common"));

  for (const std::filesystem::path& root : roots) {
    std::error_code error;
    if (!std::filesystem::is_directory(root, error) || error) continue;
    for (const auto& entry : std::filesystem::directory_iterator(root, error)) {
      if (error) break;
      const std::string name = entry.path().filename().string();
      if (name.rfind("Proton", 0) == 0 &&
          Executable(entry.path() / "proton")) {
        found.push_back(entry.path() / "proton");
      }
    }
  }
  std::sort(found.begin(), found.end());
  std::reverse(found.begin(), found.end());
  return found;
}

bool RunPrefixCommand(const WineLaunchPlan& plan, std::string_view command,
                      std::string* error) {
  std::vector<std::string> arguments = {plan.executable.string()};
  if (plan.proton) arguments.emplace_back("run");
  arguments.emplace_back(std::string(command));

  std::vector<char*> argv;
  argv.reserve(arguments.size() + 1);
  for (std::string& argument : arguments) argv.push_back(argument.data());
  argv.push_back(nullptr);

  const pid_t child = fork();
  if (child < 0) {
    if (error != nullptr) *error = "cannot start Wine prefix setup";
    return false;
  }
  if (child == 0) {
    const int null_input = open("/dev/null", O_RDONLY | O_CLOEXEC);
    const int null_output = open("/dev/null", O_WRONLY | O_CLOEXEC);
    if (null_input >= 0) (void)dup2(null_input, STDIN_FILENO);
    if (null_output >= 0) {
      (void)dup2(null_output, STDOUT_FILENO);
      (void)dup2(null_output, STDERR_FILENO);
    }
    for (const std::string& variable : plan.environment) {
      const std::size_t separator = variable.find('=');
      if (separator != std::string::npos) {
        (void)setenv(variable.substr(0, separator).c_str(),
                     variable.substr(separator + 1).c_str(), 1);
      }
    }
    (void)execv(plan.executable.c_str(), argv.data());
    _exit(127);
  }
  int status = 0;
  for (int attempt = 0; attempt < 600; ++attempt) {
    const pid_t result = waitpid(child, &status, WNOHANG);
    if (result == child) return WIFEXITED(status) && WEXITSTATUS(status) == 0;
    if (result < 0 && errno != EINTR) break;
    usleep(100000);
  }
  (void)kill(child, SIGTERM);
  (void)waitpid(child, &status, 0);
  if (error != nullptr) *error = "Wine prefix setup timed out";
  return false;
}

}  // namespace

const std::string* WineLaunchPlan::FindEnvironmentVariable(
    std::string_view name) const {
  for (const std::string& variable : environment) {
    if (variable.size() > name.size() && variable.substr(0, name.size()) == name &&
        variable[name.size()] == '=') {
      return &variable;
    }
  }
  return nullptr;
}

bool DiscoverWine(const StudioPaths& paths, const StudioConfig& config,
                  const runtime::Environment& environment, WineLaunchPlan* plan,
                  std::string* error) {
  if (plan == nullptr) {
    if (error != nullptr) *error = "no Wine launch plan supplied";
    return false;
  }
  *plan = WineLaunchPlan{};

  std::filesystem::path executable;
  if (config.wine_binary != "auto" && !config.wine_binary.empty()) {
    executable = config.wine_binary;
    if (!Executable(executable) && executable.is_relative()) {
      executable = FindInPath(executable.string());
    }
  } else {
    const std::string override = environment.GetOr("RONUX_STUDIO_WINE", "");
    const std::string wine = environment.GetOr("WINE", "");
    if (!override.empty()) executable = override;
    if (!Executable(executable) && !wine.empty()) executable = wine;
    if (!Executable(executable)) executable = FindInPath("wine64");
    if (!Executable(executable)) executable = FindInPath("wine");
  }
  if (!Executable(executable)) {
    for (const std::filesystem::path& proton : ProtonInstallations(environment)) {
      executable = proton;
      plan->proton = true;
      break;
    }
  } else {
    const std::string name = executable.filename().string();
    plan->proton = name == "proton" || name == "protontricks";
  }
  if (!Executable(executable)) {
    if (error != nullptr) {
      *error =
          "Wine was not found. Install wine64 or Proton, or set "
          "wine.binary in ~/.config/ronux-studio/config.yaml.";
    }
    return false;
  }

  std::filesystem::path prefix;
  if (config.wine_prefix != "auto" && !config.wine_prefix.empty()) {
    prefix = config.wine_prefix;
  } else {
    const std::string override =
        environment.GetOr("RONUX_STUDIO_WINEPREFIX", "");
    const std::string existing = environment.GetOr("WINEPREFIX", "");
    if (!override.empty()) prefix = override;
    else if (!existing.empty()) prefix = existing;
    else prefix = paths.base / "wineprefix";
  }
  std::error_code filesystem_error;
  std::filesystem::create_directories(prefix, filesystem_error);
  if (filesystem_error) {
    if (error != nullptr) *error = "cannot create the Wine prefix directory";
    return false;
  }

  plan->executable = executable;
  plan->prefix = prefix;
  plan->environment.push_back("WINEPREFIX=" + prefix.string());
  plan->environment.emplace_back("WINEARCH=win64");
  plan->environment.push_back("WINEDEBUG=" +
                              (config.wine_debug.empty() ? std::string("-all")
                                                         : config.wine_debug));
  if (config.renderer == "vulkan") {
    plan->environment.emplace_back("WINE_D3D_CONFIG=renderer=vulkan");
  } else if (config.renderer == "opengl") {
    plan->environment.emplace_back("WINE_D3D_CONFIG=renderer=gl");
    plan->environment.emplace_back("PROTON_USE_WINED3D=1");
  }
  if (plan->proton) {
    plan->environment.push_back("STEAM_COMPAT_DATA_PATH=" + prefix.string());
    plan->environment.push_back("STEAM_COMPAT_CLIENT_INSTALL_PATH=" +
                                environment.GetOr("HOME", "/") +
                                std::string("/.steam/steam"));
  }
  return true;
}

bool PrepareWinePrefix(const WineLaunchPlan& plan, std::string* error) {
  std::error_code filesystem_error;
  if (std::filesystem::exists(plan.prefix / "drive_c/windows/system32",
                              filesystem_error)) {
    return true;
  }
  return RunPrefixCommand(plan, "cmd /c exit 0", error);
}

bool StartStudio(const WineLaunchPlan& plan,
                 const std::filesystem::path& studio_folder,
                 const std::filesystem::path& log_file,
                 std::string_view arguments, pid_t* process_id,
                 std::string* error) {
  if (process_id == nullptr) {
    if (error != nullptr) *error = "no process output supplied";
    return false;
  }
  const std::filesystem::path executable =
      studio_folder / kStudioExecutable;
  std::vector<std::string> arguments_storage = {plan.executable.string()};
  if (plan.proton) arguments_storage.emplace_back("run");
  arguments_storage.push_back(executable.string());
  if (!arguments.empty()) arguments_storage.emplace_back(arguments);

  int pipe_descriptors[2] = {-1, -1};
  if (pipe2(pipe_descriptors, O_CLOEXEC) != 0) {
    if (error != nullptr) *error = "cannot create a process status pipe";
    return false;
  }
  const pid_t child = fork();
  if (child < 0) {
    close(pipe_descriptors[0]);
    close(pipe_descriptors[1]);
    if (error != nullptr) *error = "cannot start Roblox Studio";
    return false;
  }
  if (child == 0) {
    close(pipe_descriptors[0]);
    const int null_input = open("/dev/null", O_RDONLY | O_CLOEXEC);
    const int log_output =
        open(log_file.c_str(), O_WRONLY | O_CREAT | O_APPEND | O_CLOEXEC, 0600);
    if (null_input >= 0) (void)dup2(null_input, STDIN_FILENO);
    if (log_output >= 0) {
      (void)dup2(log_output, STDOUT_FILENO);
      (void)dup2(log_output, STDERR_FILENO);
    }
    for (const std::string& variable : plan.environment) {
      const std::size_t separator = variable.find('=');
      if (separator != std::string::npos) {
        (void)setenv(variable.substr(0, separator).c_str(),
                     variable.substr(separator + 1).c_str(), 1);
      }
    }
    if (chdir(studio_folder.c_str()) != 0) {
      const int failure = errno;
      (void)write(pipe_descriptors[1], &failure, sizeof(failure));
      _exit(127);
    }
    std::vector<char*> argv;
    argv.reserve(arguments_storage.size() + 1);
    for (std::string& argument : arguments_storage) argv.push_back(argument.data());
    argv.push_back(nullptr);
    (void)execv(plan.executable.c_str(), argv.data());
    const int failure = errno;
    (void)write(pipe_descriptors[1], &failure, sizeof(failure));
    _exit(127);
  }

  close(pipe_descriptors[1]);
  int child_error = 0;
  const ssize_t received = read(pipe_descriptors[0], &child_error,
                                sizeof(child_error));
  close(pipe_descriptors[0]);
  if (received == static_cast<ssize_t>(sizeof(child_error))) {
    int status = 0;
    (void)waitpid(child, &status, 0);
    if (error != nullptr) {
      *error = std::string("cannot start Roblox Studio: ") +
               std::strerror(child_error);
    }
    return false;
  }
  *process_id = child;
  return true;
}

bool PollStudioProcess(pid_t process_id, int* status) {
  if (process_id <= 0) return true;
  const pid_t result = waitpid(process_id, status, WNOHANG);
  if (result == process_id) return true;
  return result < 0 && errno == ECHILD;
}

bool WaitForStudioProcess(pid_t process_id, int* status) {
  if (process_id <= 0) return true;
  pid_t result = -1;
  do {
    result = waitpid(process_id, status, 0);
  } while (result < 0 && errno == EINTR);
  return result == process_id || (result < 0 && errno == ECHILD);
}

bool TerminateStudioProcess(pid_t process_id) {
  return process_id > 0 && kill(process_id, SIGTERM) == 0;
}

}  // namespace ronux::studio7
