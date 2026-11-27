#ifndef RONUX_UPDATE_UPDATE_CONFIG_H_
#define RONUX_UPDATE_UPDATE_CONFIG_H_

#include <filesystem>
#include <string>
#include <vector>

namespace ronux::update {

struct UpdateConfig {
  bool automatic = true;
  bool launch_after_update = false;
  std::string source = "apk-pure";
  std::string apk_directory;
  std::string github_repository = "SPDMTiahh/roblox-updates";
};

struct UpdateConfigResult {
  UpdateConfig config;
  bool file_loaded = false;
  std::vector<std::string> warnings;
  std::string error;

  explicit operator bool() const { return error.empty(); }
};

UpdateConfigResult LoadUpdateConfig(const std::filesystem::path& path);

}  // namespace ronux::update

#endif  // RONUX_UPDATE_UPDATE_CONFIG_H_
