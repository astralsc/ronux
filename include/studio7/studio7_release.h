#ifndef RONUX_STUDIO7_RELEASE_H_
#define RONUX_STUDIO7_RELEASE_H_

#include <cstdint>
#include <string>
#include <string_view>

namespace ronux::studio7 {

struct StudioRelease {
  std::string version;
  std::string name;
  std::uint64_t download_bytes = 0;
};

bool ParseStudioVersionJson(std::string_view json, StudioRelease* release,
                            std::string* error = nullptr);

std::string StudioPackageUrl(std::string_view version,
                             std::string_view package);

bool IsSafeStudioVersion(std::string_view version);

}  // namespace ronux::studio7

#endif  // RONUX_STUDIO7_RELEASE_H_
