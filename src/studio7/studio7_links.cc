#include "studio7/studio7_links.h"

#include <fcntl.h>
#include <sys/wait.h>
#include <unistd.h>

#include <array>
#include <cerrno>
#include <cstdio>
#include <string>
#include <vector>

namespace ronux::studio7 {
namespace {

struct CommandResult {
  std::string output;
  int exit_code = -1;
};

CommandResult RunCommand(const std::vector<std::string>& arguments) {
  CommandResult result;
  int descriptors[2] = {-1, -1};
  if (pipe2(descriptors, O_CLOEXEC) != 0) return result;
  const pid_t child = fork();
  if (child < 0) {
    close(descriptors[0]);
    close(descriptors[1]);
    return result;
  }
  if (child == 0) {
    close(descriptors[0]);
    const int null_input = open("/dev/null", O_RDONLY | O_CLOEXEC);
    if (null_input >= 0) (void)dup2(null_input, STDIN_FILENO);
    (void)dup2(descriptors[1], STDOUT_FILENO);
    (void)dup2(descriptors[1], STDERR_FILENO);
    std::vector<char*> argv;
    argv.reserve(arguments.size() + 1);
    for (const std::string& argument : arguments) {
      argv.push_back(const_cast<char*>(argument.c_str()));
    }
    argv.push_back(nullptr);
    (void)execvp("gio", argv.data());
    _exit(127);
  }
  close(descriptors[1]);
  char buffer[1024];
  ssize_t received = 0;
  while ((received = read(descriptors[0], buffer, sizeof(buffer))) > 0) {
    result.output.append(buffer, static_cast<std::size_t>(received));
  }
  close(descriptors[0]);
  int status = 0;
  while (waitpid(child, &status, 0) < 0 && errno == EINTR) {
  }
  result.exit_code = WIFEXITED(status) ? WEXITSTATUS(status) : -1;
  return result;
}

std::string CurrentHandler(std::string_view mime) {
  const CommandResult result = RunCommand({"gio", "mime", std::string(mime)});
  if (result.exit_code != 0) return {};
  const std::size_t colon = result.output.find(':');
  if (colon == std::string::npos) return {};
  std::string handler = result.output.substr(colon + 1);
  const std::size_t newline = handler.find('\n');
  if (newline != std::string::npos) handler.erase(newline);
  while (!handler.empty() && handler.front() == ' ') handler.erase(0, 1);
  while (!handler.empty() && handler.back() == ' ') handler.pop_back();
  return handler;
}

bool SetHandler(std::string_view mime, const std::string& handler,
                std::string* error) {
  const CommandResult result =
      RunCommand({"gio", "mime", std::string(mime), handler});
  if (result.exit_code != 0) {
    if (error != nullptr) {
      *error = "cannot set " + std::string(mime) + " with gio mime";
    }
    return false;
  }
  return true;
}

std::string StateKey(std::string_view mime) {
  return "link." + std::string(mime);
}

}  // namespace

bool StudioSchemeLinksEnabled(const StudioState& state) {
  return state.Get("links.register") == "true";
}

bool SetStudioSchemeLinks(const StudioPaths& paths, StudioState* state,
                          bool enabled, std::string* error) {
  if (state == nullptr) {
    if (error != nullptr) *error = "no state supplied";
    return false;
  }
  constexpr std::array<const char*, 2> kSchemes = {kStudioAuthScheme,
                                                  kStudioGameScheme};
  for (const char* scheme : kSchemes) {
    const std::string key = StateKey(scheme);
    if (enabled) {
      if (state->Get(key).empty()) {
        const std::string current = CurrentHandler(scheme);
        if (!current.empty() && current != kDesktopEntryId) {
          state->Set(key, current);
        }
      }
      if (!SetHandler(scheme, kDesktopEntryId, error)) return false;
    } else {
      const std::string previous = state->Get(key);
      if (!previous.empty() && previous != kDesktopEntryId) {
        if (!SetHandler(scheme, previous, error)) return false;
      }
      state->Set(key, "");
    }
  }
  state->Set("links.register", enabled ? "true" : "false");
  WriteLogLine(paths, std::string("roblox-studio links ") +
                          (enabled ? "registered" : "restored"));
  return true;
}

}  // namespace ronux::studio7
