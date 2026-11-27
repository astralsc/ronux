#include "studio7/studio7_release.h"

#include <nlohmann/json.hpp>

#include <string>
#include <string_view>

#include "studio7/studio7_paths.h"

namespace ronux::studio7 {
namespace {

bool IsSafeUrlComponent(std::string_view value) {
  if (value.empty() || value.size() > 160) return false;
  for (const char character : value) {
    const bool allowed =
        (character >= 'a' && character <= 'z') ||
        (character >= 'A' && character <= 'Z') ||
        (character >= '0' && character <= '9') || character == '-' ||
        character == '_' || character == '.';
    if (!allowed) return false;
  }
  return true;
}

}  // namespace

bool IsSafeStudioVersion(std::string_view version) {
  return version.rfind("version-", 0) == 0 && IsSafeVersionId(version) &&
         version.size() > 8;
}

bool ParseStudioVersionJson(std::string_view json, StudioRelease* release,
                            std::string* error) {
  if (release == nullptr) {
    if (error != nullptr) *error = "no release output supplied";
    return false;
  }
  const nlohmann::json document =
      nlohmann::json::parse(json.begin(), json.end(), nullptr, false);
  if (document.is_discarded() || !document.is_object() ||
      !document.contains("clientVersionUpload") ||
      !document["clientVersionUpload"].is_string()) {
    if (error != nullptr) {
      *error = "Roblox's answer about the current version could not be read";
    }
    return false;
  }
  const std::string version = document["clientVersionUpload"].get<std::string>();
  if (!IsSafeStudioVersion(version)) {
    if (error != nullptr) *error = "Roblox returned an unusable Studio version";
    return false;
  }
  release->version = version;
  release->name = "unnamed Studio";
  if (document.contains("version") && document["version"].is_string()) {
    const std::string name = document["version"].get<std::string>();
    if (!name.empty() && name.size() <= 64) release->name = name;
  }
  return true;
}

std::string StudioPackageUrl(std::string_view version,
                             std::string_view package) {
  if (!IsSafeUrlComponent(version) || !IsSafeUrlComponent(package)) return {};
  return std::string(kStudioPackageHost) + std::string(version) + "-" +
         std::string(package);
}

}  // namespace ronux::studio7
