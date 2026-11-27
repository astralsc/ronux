#ifndef RONUX_STUDIO7_APP_H_
#define RONUX_STUDIO7_APP_H_

#include <mutex>
#include <string>
#include <string_view>

#include "studio7/studio7_config.h"
#include "studio7/studio7_payload.h"
#include "studio7/studio7_paths.h"
#include "studio7/studio7_state.h"

namespace ronux::studio7 {

// The controller shared by the launcher window and the command line modes.
class StudioApp {
 public:
  explicit StudioApp(StudioPaths paths);

  bool Reload(std::string* error = nullptr);
  bool SaveConfig(std::string* error = nullptr);

  StudioCheckResult CheckLatest(StudioRelease* release, bool with_size,
                                std::string* error);

  bool InstallLatest(const CancelToken& cancel,
                     const ProgressCallback& progress, std::string* error);

  // Installs, switches to and launches the active version. A starter that
  // exits immediately rolls back to the previous version, like the Windows
  // launcher does.
  bool Open(std::string_view arguments, std::string* error);

  bool Remove(std::string* error);
  bool ApplyMods(std::string* error);
  bool RefreshLinks(std::string* error);

  std::string DescribeStatus() const;
  std::string CurrentVersion() const { return CurrentStudioVersion(state_); }
  std::string CurrentName() const { return CurrentStudioName(state_); }

  const StudioPaths& Paths() const { return paths_; }
  const StudioConfig& Config() const { return config_; }
  const StudioState& State() const { return state_; }
  StudioConfig& MutableConfig() { return config_; }

 private:
  void SwitchTo(const StudioRelease& release);
  bool FallBack(std::string_view failed_version, std::string* error);
  void RemoveOldVersions();

  mutable std::mutex mutex_;
  StudioPaths paths_;
  StudioConfig config_;
  StudioState state_;
};

int RunStudioUi(StudioApp* app, std::string_view arguments);

}  // namespace ronux::studio7

#endif  // RONUX_STUDIO7_APP_H_
