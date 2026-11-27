#ifndef RONUX_STUDIO7_PAYLOAD_H_
#define RONUX_STUDIO7_PAYLOAD_H_

#include <atomic>
#include <functional>
#include <string>

#include "studio7/studio7_paths.h"
#include "studio7/studio7_release.h"
#include "studio7/studio7_state.h"

namespace ronux::studio7 {

struct CancelToken {
  std::atomic<bool> cancelled{false};

  bool Cancelled() const { return cancelled.load(); }
  void Cancel() { cancelled.store(true); }
};

using ProgressCallback =
    std::function<void(double fraction, const std::string& message)>;

enum class StudioCheckResult {
  kFailed,
  kCurrent,
  kNewer,
  kRefused,
};

StudioCheckResult CheckStudioRelease(const StudioPaths& paths,
                                     const StudioState& state,
                                     StudioRelease* latest, bool with_size,
                                     std::string* error);

bool InstallStudioRelease(const StudioPaths& paths,
                          const StudioRelease& release,
                          const CancelToken& cancel,
                          const ProgressCallback& progress, std::string* error);

bool DownloadStudioRelease(const StudioPaths& paths,
                           const StudioRelease& release,
                           const CancelToken& cancel,
                           const ProgressCallback& progress, std::string* error);

bool UnpackStudioRelease(const StudioPaths& paths,
                         const StudioRelease& release,
                         const CancelToken& cancel,
                         const ProgressCallback& progress, std::string* error);

}  // namespace ronux::studio7

#endif  // RONUX_STUDIO7_PAYLOAD_H_
