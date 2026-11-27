#ifndef RONUX_STUDIO7_WINE_H_
#define RONUX_STUDIO7_WINE_H_

#include <sys/types.h>

#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

#include "runtime/environment.h"
#include "studio7/studio7_config.h"
#include "studio7/studio7_paths.h"

namespace ronux::studio7 {

struct WineLaunchPlan {
  std::filesystem::path executable;
  std::filesystem::path prefix;
  std::vector<std::string> environment;
  bool proton = false;

  const std::string* FindEnvironmentVariable(std::string_view name) const;
};

bool DiscoverWine(const StudioPaths& paths, const StudioConfig& config,
                  const runtime::Environment& environment, WineLaunchPlan* plan,
                  std::string* error);

bool PrepareWinePrefix(const WineLaunchPlan& plan, std::string* error);

bool StartStudio(const WineLaunchPlan& plan,
                 const std::filesystem::path& studio_folder,
                 const std::filesystem::path& log_file,
                 std::string_view arguments, pid_t* process_id,
                 std::string* error);

// Returns true when the process has exited and fills in its raw wait status.
bool PollStudioProcess(pid_t process_id, int* status);

bool WaitForStudioProcess(pid_t process_id, int* status);

bool TerminateStudioProcess(pid_t process_id);

}  // namespace ronux::studio7

#endif  // RONUX_STUDIO7_WINE_H_
