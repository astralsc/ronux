#include "studio7/studio7_paths.h"

#include <sys/stat.h>

#include <algorithm>
#include <chrono>
#include <ctime>
#include <fstream>
#include <sstream>
#include <system_error>
#include <vector>

namespace ronux::studio7 {
namespace {

std::filesystem::path XdgDirectory(const runtime::Environment& environment,
                                   std::string_view variable,
                                   std::string_view fallback_suffix) {
  const std::string custom = environment.GetOr(variable, "");
  if (!custom.empty() && custom.front() == '/') return custom;
  const std::string home = environment.GetOr("HOME", "/");
  return std::filesystem::path(home) / fallback_suffix;
}

}  // namespace

StudioPaths ResolveStudioPaths(const runtime::Environment& environment) {
  StudioPaths paths;
  const std::string custom_root = environment.GetOr("RONUX_STUDIO_ROOT", "");

  paths.custom_root = !custom_root.empty();
  paths.base = paths.custom_root
                   ? std::filesystem::path(custom_root)
                   : XdgDirectory(environment, "XDG_DATA_HOME",
                                  ".local/share") /
                         "ronux-studio";
  paths.versions = paths.base / "Versions";
  paths.downloads = paths.base / "Downloads";
  paths.mods = paths.base / "Mods";
  paths.state_file = paths.base / "ronux-studio.ini";
  paths.log_file = paths.base / "ronux-studio.log";

  const std::string custom_config =
      environment.GetOr("RONUX_STUDIO_CONFIG", "");
  paths.config_file =
      !custom_config.empty()
          ? std::filesystem::path(custom_config)
          : XdgDirectory(environment, "XDG_CONFIG_HOME", ".config") /
                "ronux-studio" / "config.yaml";
  return paths;
}

bool EnsureStudioDirectories(const StudioPaths& paths, std::string* error) {
  std::error_code filesystem_error;
  for (const auto& directory : {paths.base, paths.versions, paths.downloads,
                                paths.mods, paths.config_file.parent_path()}) {
    if (directory.empty()) continue;
    std::filesystem::create_directories(directory, filesystem_error);
    if (filesystem_error) {
      if (error != nullptr) {
        *error = "cannot create " + directory.string() + ": " +
                 filesystem_error.message();
      }
      return false;
    }
  }
  return true;
}

std::filesystem::path StudioVersionFolder(const StudioPaths& paths,
                                           std::string_view version) {
  if (!IsSafeVersionId(version)) return {};
  return paths.versions / std::string(version);
}

bool IsStudioVersionReady(const StudioPaths& paths, std::string_view version) {
  const std::filesystem::path folder = StudioVersionFolder(paths, version);
  if (folder.empty()) return false;
  std::error_code error;
  return std::filesystem::is_regular_file(folder / kReadyMarker, error) &&
         !error &&
         std::filesystem::is_regular_file(folder / kStudioExecutable, error) &&
         !error;
}

bool IsSafeVersionId(std::string_view version) {
  if (version.empty() || version == "." || version == ".." ||
      version.size() > 128) {
    return false;
  }
  for (const char character : version) {
    const bool allowed =
        (character >= 'a' && character <= 'z') ||
        (character >= 'A' && character <= 'Z') ||
        (character >= '0' && character <= '9') || character == '-' ||
        character == '_' || character == '.';
    if (!allowed) return false;
  }
  return true;
}

void WriteLogLine(const StudioPaths& paths, std::string_view message) {
  std::error_code error;
  if (!std::filesystem::exists(paths.log_file, error) ||
      std::filesystem::file_size(paths.log_file, error) > 1024U * 1024U) {
    std::filesystem::rename(paths.log_file, paths.base / "ronux-studio.old.log",
                            error);
  }

  const auto now = std::chrono::system_clock::now();
  const std::time_t seconds = std::chrono::system_clock::to_time_t(now);
  const auto milliseconds =
      std::chrono::duration_cast<std::chrono::milliseconds>(
          now.time_since_epoch()) %
      1000;
  std::tm local_time{};
  localtime_r(&seconds, &local_time);
  char stamp[80];
  std::snprintf(stamp, sizeof(stamp), "%04d-%02d-%02d %02d:%02d:%02d.%03d",
                local_time.tm_year + 1900, local_time.tm_mon + 1,
                local_time.tm_mday, local_time.tm_hour, local_time.tm_min,
                local_time.tm_sec, static_cast<int>(milliseconds.count()));

  std::ofstream log(paths.log_file, std::ios::app);
  if (log.is_open()) {
    log << stamp << ' ' << message << '\n';
  }
}

std::string ReadLogTail(const StudioPaths& paths, std::size_t maximum_lines) {
  std::ifstream log(paths.log_file);
  if (!log.is_open()) return {};
  std::vector<std::string> lines;
  std::string line;
  while (std::getline(log, line)) {
    lines.push_back(line);
    if (lines.size() > maximum_lines * 2) {
      lines.erase(lines.begin(), lines.begin() + lines.size() - maximum_lines);
    }
  }
  if (lines.size() > maximum_lines) {
    lines.erase(lines.begin(), lines.end() - maximum_lines);
  }
  std::ostringstream out;
  for (const std::string& entry : lines) out << entry << '\n';
  return out.str();
}

}  // namespace ronux::studio7
