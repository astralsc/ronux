#ifndef RONUX_STUDIO7_PATHS_H_
#define RONUX_STUDIO7_PATHS_H_

#include <filesystem>
#include <string>
#include <string_view>

#include "runtime/environment.h"

namespace ronux::studio7 {

inline constexpr char kStudio7Version[] = "0.3-linux";

inline constexpr char kStudioVersionUrl[] =
    "https://clientsettingscdn.roblox.com/v2/client-version/WindowsStudio64";
inline constexpr char kStudioPackageHost[] = "https://setup.rbxcdn.com/";
inline constexpr char kStudioExecutable[] = "RobloxStudioBeta.exe";
inline constexpr char kReadyMarker[] = ".ready";
inline constexpr char kDesktopEntryId[] = "ronux-studio.desktop";

struct StudioPaths {
  std::filesystem::path base;
  std::filesystem::path versions;
  std::filesystem::path downloads;
  std::filesystem::path mods;
  std::filesystem::path state_file;
  std::filesystem::path config_file;
  std::filesystem::path log_file;
  bool custom_root = false;
};

StudioPaths ResolveStudioPaths(const runtime::Environment& environment);

bool EnsureStudioDirectories(const StudioPaths& paths, std::string* error);

std::filesystem::path StudioVersionFolder(const StudioPaths& paths,
                                           std::string_view version);

bool IsStudioVersionReady(const StudioPaths& paths, std::string_view version);

bool IsSafeVersionId(std::string_view version);

void WriteLogLine(const StudioPaths& paths, std::string_view message);

std::string ReadLogTail(const StudioPaths& paths, std::size_t maximum_lines);

}  // namespace ronux::studio7

#endif  // RONUX_STUDIO7_PATHS_H_
