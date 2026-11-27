#include <cstdio>
#include <iostream>
#include <string>
#include <string_view>
#include <vector>

#include "runtime/environment.h"
#include "studio7/studio7_app.h"
#include "studio7/studio7_paths.h"
#include "studio7/studio7_release.h"

namespace ronux::studio7 {
namespace {

enum class Action {
  kUi,
  kCheck,
  kInstall,
  kRemove,
  kOpen,
  kBackground,
  kHelp,
  kVersion,
};

void PrintHelp(std::string_view program) {
  std::cout << "Usage: " << program << " [option] [arguments...]\n\n"
            << "Ronux Studio downloads Roblox Studio and runs it through "
               "Wine or Proton.\n\n"
            << "Options:\n"
            << "  --check            Check the installed version and the "
               "latest release\n"
            << "  --install          Download and switch to the latest "
               "Roblox Studio\n"
            << "  --remove           Remove installed Studio versions and "
               "local state\n"
            << "  --open [args...]   Install if needed, then start Roblox "
               "Studio\n"
            << "  roblox-studio:...  Start Studio with a roblox-studio scheme "
               "link\n"
            << "  --background       Refresh links and perform automatic "
               "updates\n"
            << "  --version          Print the Ronux Studio version\n"
            << "  --help             Print this help\n\n"
            << "With no options the graphical launcher is shown. Use -- to "
               "pass arguments\n"
            << "through to Roblox Studio when no command line option is "
               "given.\n";
}

bool HasPrefix(std::string_view value, std::string_view prefix) {
  return value.size() >= prefix.size() &&
         value.compare(0, prefix.size(), prefix) == 0;
}

bool IsStudioLink(std::string_view value) {
  return HasPrefix(value, "roblox-studio:") ||
         HasPrefix(value, "roblox-studio-auth:");
}

std::string QuoteArgument(std::string_view value) {
  if (value.find_first_of(" \t\n\"") == std::string_view::npos) {
    return std::string(value);
  }
  std::string quoted = "\"";
  for (const char character : value) {
    if (character == '"') quoted.push_back('\\');
    quoted.push_back(character);
  }
  quoted.push_back('"');
  return quoted;
}

std::string JoinArguments(const std::vector<std::string>& arguments,
                          std::size_t first) {
  std::string joined;
  for (std::size_t index = first; index < arguments.size(); ++index) {
    if (index > first) joined.push_back(' ');
    joined += QuoteArgument(arguments[index]);
  }
  return joined;
}

struct CommandLine {
  Action action = Action::kUi;
  std::string arguments;
};

CommandLine ParseCommandLine(const std::vector<std::string>& arguments,
                             bool* invalid) {
  CommandLine command;
  *invalid = false;
  if (arguments.size() == 1 && IsStudioLink(arguments[0])) {
    command.action = Action::kOpen;
    command.arguments = QuoteArgument(arguments[0]);
    return command;
  }

  for (std::size_t index = 0; index < arguments.size(); ++index) {
    const std::string& argument = arguments[index];
    if (argument == "--help" || argument == "-h") {
      command.action = Action::kHelp;
      return command;
    }
    if (argument == "--version" || argument == "-V") {
      command.action = Action::kVersion;
      return command;
    }
    if (argument == "--check") {
      command.action = Action::kCheck;
      continue;
    }
    if (argument == "--install") {
      command.action = Action::kInstall;
      continue;
    }
    if (argument == "--remove") {
      command.action = Action::kRemove;
      continue;
    }
    if (argument == "--background") {
      command.action = Action::kBackground;
      continue;
    }
    if (argument == "--open") {
      command.action = Action::kOpen;
      command.arguments = JoinArguments(arguments, index + 1);
      return command;
    }
    if (argument == "--") {
      const std::string joined = JoinArguments(arguments, index + 1);
      if (!joined.empty()) {
        if (!command.arguments.empty()) command.arguments.push_back(' ');
        command.arguments += joined;
      }
      break;
    }
    if (!argument.empty() && argument[0] == '-') {
      *invalid = true;
      command.action = Action::kHelp;
      return command;
    }
    if (!command.arguments.empty()) command.arguments.push_back(' ');
    command.arguments += QuoteArgument(argument);
  }
  return command;
}

void ReportProgress(double fraction, const std::string& message) {
  if (fraction >= 0.0 && fraction <= 1.0) {
    std::cout << '[' << static_cast<int>(fraction * 100.0) << "%] ";
  }
  std::cout << message << '\n';
}

}  // namespace
}  // namespace ronux::studio7

int main(int argc, char** argv) {
  using namespace ronux::studio7;

  const std::vector<std::string> arguments(argv + 1, argv + argc);
  bool invalid = false;
  const CommandLine command = ParseCommandLine(arguments, &invalid);
  const std::string program = argc > 0 ? argv[0] : "ronux-studio";

  if (invalid) {
    std::cerr << "ronux-studio: unknown option\n\n";
    PrintHelp(program);
    return 2;
  }
  if (command.action == Action::kHelp) {
    PrintHelp(program);
    return 0;
  }
  if (command.action == Action::kVersion) {
    std::cout << "Ronux Studio " << kStudio7Version << '\n';
    return 0;
  }

  const ronux::runtime::ProcessEnvironment environment;
  StudioApp app(ResolveStudioPaths(environment));
  std::string error;
  if (!app.Reload(&error)) {
    std::cerr << "ronux-studio: " << error << '\n';
    return 1;
  }

  switch (command.action) {
    case Action::kCheck: {
      StudioRelease release;
      const StudioCheckResult result = app.CheckLatest(&release, false, &error);
      if (result == StudioCheckResult::kFailed) {
        std::cerr << "ronux-studio: " << error << '\n';
        return 1;
      }
      std::cout << app.DescribeStatus() << '\n';
      switch (result) {
        case StudioCheckResult::kCurrent:
          std::cout << "Roblox Studio " << release.name << " ("
                    << release.version << ") is up to date.\n";
          break;
        case StudioCheckResult::kNewer:
          std::cout << "Roblox Studio " << release.name << " ("
                    << release.version << ") is available.\n";
          break;
        case StudioCheckResult::kRefused:
          std::cout << "Roblox Studio " << release.name << " ("
                    << release.version
                    << ") is available but was refused after a failed "
                       "start.\n";
          break;
        case StudioCheckResult::kFailed:
          break;
      }
      return 0;
    }
    case Action::kInstall:
      if (!app.InstallLatest(CancelToken{}, ReportProgress, &error)) {
        std::cerr << "ronux-studio: " << error << '\n';
        return 1;
      }
      std::cout << app.DescribeStatus() << '\n';
      return 0;
    case Action::kRemove:
      if (!app.Remove(&error)) {
        std::cerr << "ronux-studio: " << error << '\n';
        return 1;
      }
      std::cout << "Roblox Studio files removed.\n";
      return 0;
    case Action::kOpen:
      if (!app.Open(command.arguments, &error)) {
        std::cerr << "ronux-studio: " << error << '\n';
        return 1;
      }
      return 0;
    case Action::kBackground:
      if (!app.RefreshLinks(&error)) {
        std::cerr << "ronux-studio: " << error << '\n';
        return 1;
      }
      if (app.Config().automatic_updates &&
          !app.InstallLatest(CancelToken{}, {}, &error)) {
        std::cerr << "ronux-studio: automatic update failed: " << error << '\n';
        return 1;
      }
      return 0;
    case Action::kUi:
    case Action::kHelp:
    case Action::kVersion:
      break;
  }

  return RunStudioUi(&app, command.arguments);
}
