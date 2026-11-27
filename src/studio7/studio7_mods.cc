#include "studio7/studio7_mods.h"

#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

#include <algorithm>
#include <array>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "studio7/studio7_paths.h"

namespace ronux::studio7 {
namespace {

constexpr char kJournalName[] = "ronux-studio.mods";
constexpr char kKeepFolder[] = ".s7keep";
constexpr int kMaximumDepth = 12;
constexpr std::size_t kMaximumSwaps = 4096;

constexpr std::array<const char*, 2> kArrowTargets = {
    "content/textures/Cursors/KeyboardMouse/ArrowFarCursor.png",
    "content/textures/ArrowFarCursor.png",
};
constexpr std::array<const char*, 2> kHandTargets = {
    "content/textures/Cursors/KeyboardMouse/ArrowCursor.png",
    "content/textures/ArrowCursor.png",
};
constexpr std::array<const char*, 4> kFontTargets = {
    "content/fonts/BuilderSans-Regular.otf",
    "content/fonts/BuilderSans-Medium.otf",
    "content/fonts/BuilderSans-Bold.otf",
    "content/fonts/BuilderSans-ExtraBold.otf",
};
constexpr std::array<const char*, 11> kMediaExtensions = {
    ".png", ".jpg", ".jpeg", ".tga", ".dds", ".ktx", ".ttf",
    ".otf", ".ogg", ".mp3", ".wav",
};

struct Swap {
  std::string relative;
  std::filesystem::path source;
  bool added = false;
};

bool SafeRelative(std::string_view relative) {
  if (relative.empty() || relative.front() == '/' ||
      relative.find(':') != std::string_view::npos ||
      relative.find('\\') != std::string_view::npos) {
    return false;
  }
  std::size_t position = 0;
  while (position < relative.size()) {
    const std::size_t end = relative.find('/', position);
    const std::string_view component =
        relative.substr(position, end == std::string_view::npos
                                       ? std::string_view::npos
                                       : end - position);
    if (component == ".." || component == ".s7keep") return false;
    if (end == std::string_view::npos) break;
    position = end + 1;
  }
  return true;
}

bool RegularFile(const std::filesystem::path& path) {
  std::error_code error;
  return std::filesystem::is_regular_file(path, error) && !error;
}

void AddSwap(std::vector<Swap>* swaps, std::string relative,
             const std::filesystem::path& source, bool added) {
  if (swaps->size() >= kMaximumSwaps || !SafeRelative(relative) ||
      !RegularFile(source)) {
    return;
  }
  const auto existing = std::find_if(
      swaps->begin(), swaps->end(), [&relative](const Swap& swap) {
        return swap.relative == relative;
      });
  if (existing != swaps->end()) return;
  swaps->push_back(Swap{std::move(relative), source, added});
}

void AddSetting(std::vector<Swap>* swaps, const std::filesystem::path& folder,
                const std::filesystem::path& source,
                const std::array<const char*, 4>& targets) {
  if (!RegularFile(source)) return;
  for (const char* target : targets) {
    if (target == nullptr) continue;
    if (RegularFile(folder / target)) AddSwap(swaps, target, source, false);
  }
}

void AddSetting(std::vector<Swap>* swaps, const std::filesystem::path& folder,
                const std::filesystem::path& source,
                const std::array<const char*, 2>& targets) {
  if (!RegularFile(source)) return;
  for (const char* target : targets) {
    if (RegularFile(folder / target)) AddSwap(swaps, target, source, false);
  }
}

void AddModsFolder(std::vector<Swap>* swaps, const std::filesystem::path& folder,
                   const std::filesystem::path& root,
                   const std::filesystem::path& relative, int depth) {
  if (depth > kMaximumDepth) return;
  std::error_code error;
  const std::filesystem::path source = root / relative;
  for (const auto& entry : std::filesystem::directory_iterator(source, error)) {
    if (error) return;
    const std::string name = entry.path().filename().string();
    const std::filesystem::path child_relative =
        relative.empty() ? std::filesystem::path(name)
                         : relative / name;
    if (entry.is_directory(error) && !error) {
      AddModsFolder(swaps, folder, root, child_relative, depth + 1);
    } else if (RegularFile(entry.path()) &&
               IsSupportedModFile(entry.path()) &&
               RegularFile(folder / child_relative)) {
      AddSwap(swaps, child_relative.string(), entry.path(), false);
    }
  }
}

}  // namespace

bool IsSupportedModFile(const std::filesystem::path& file) {
  const std::string extension = file.extension().string();
  return std::any_of(kMediaExtensions.begin(), kMediaExtensions.end(),
                     [&extension](const char* supported) {
                       return extension == supported;
                     });
}

bool UndoStudioMods(const StudioPaths& paths, std::string_view version,
                    std::string* error) {
  const std::filesystem::path folder = StudioVersionFolder(paths, version);
  if (folder.empty()) return true;
  const std::filesystem::path journal = folder / kJournalName;
  const std::filesystem::path keep = folder / kKeepFolder;
  std::error_code filesystem_error;

  std::ifstream input(journal);
  std::string line;
  bool all_restored = true;
  while (std::getline(input, line)) {
    if (!line.empty() && line.back() == '\r') line.pop_back();
    if (line.size() < 2) continue;
    const std::string relative = line.substr(1);
    if (!SafeRelative(relative)) continue;
    const std::filesystem::path target = folder / relative;
    if (line.front() == '+') {
      std::filesystem::remove(target, filesystem_error);
      continue;
    }
    const std::filesystem::path saved = keep / relative;
    if (RegularFile(saved)) {
      std::filesystem::create_directories(target.parent_path(),
                                          filesystem_error);
      std::filesystem::rename(saved, target, filesystem_error);
      if (filesystem_error) all_restored = false;
    }
  }
  if (all_restored) {
    std::filesystem::remove(journal, filesystem_error);
    std::filesystem::remove_all(keep, filesystem_error);
  } else if (error != nullptr) {
    *error = "a replaced Studio file is still in use; mods were not changed";
  }
  return all_restored;
}

bool ApplyStudioMods(const StudioPaths& paths, const StudioConfig& config,
                     std::string_view version, std::string* error) {
  const std::filesystem::path folder = StudioVersionFolder(paths, version);
  if (folder.empty()) {
    if (error != nullptr) *error = "unusable Studio version";
    return false;
  }
  if (!UndoStudioMods(paths, version, error)) return false;

  std::vector<Swap> swaps;
  AddSetting(&swaps, folder, config.arrow_cursor, kArrowTargets);
  AddSetting(&swaps, folder, config.hand_cursor, kHandTargets);
  AddSetting(&swaps, folder, config.font, kFontTargets);

  std::error_code filesystem_error;
  if (std::filesystem::is_directory(paths.mods, filesystem_error) &&
      !filesystem_error) {
    AddModsFolder(&swaps, folder, paths.mods, {}, 0);
  }

  if (!config.icon.empty() && RegularFile(config.icon)) {
    std::filesystem::create_directories(paths.base, filesystem_error);
    std::filesystem::copy_file(config.icon, paths.base / "window.png",
                               std::filesystem::copy_options::overwrite_existing,
                               filesystem_error);
    if (filesystem_error && error != nullptr) {
      *error = "cannot save the window icon";
    }
  }

  const std::filesystem::path journal = folder / kJournalName;
  std::ofstream log(journal, std::ios::app);
  if (!log.is_open()) {
    if (error != nullptr) *error = "cannot record Ronux Studio's mod journal";
    return false;
  }
  std::size_t applied = 0;
  for (const Swap& swap : swaps) {
    const std::filesystem::path target = folder / swap.relative;
    const std::filesystem::path saved = folder / kKeepFolder / swap.relative;
    bool prepared = true;
    if (!swap.added) {
      std::filesystem::create_directories(saved.parent_path(),
                                          filesystem_error);
      const std::filesystem::path fresh = saved.string() + ".new";
      std::filesystem::copy_file(target, fresh, filesystem_error);
      if (!filesystem_error) {
        std::filesystem::rename(fresh, saved, filesystem_error);
      }
      prepared = !filesystem_error;
    }
    if (!prepared) continue;
    log << (swap.added ? '+' : '=') << swap.relative << '\n';
    std::filesystem::copy_file(swap.source, target,
                               std::filesystem::copy_options::overwrite_existing,
                               filesystem_error);
    if (!filesystem_error) ++applied;
  }
  log.close();
  if (applied == 0 && swaps.empty()) {
    std::filesystem::remove(journal, filesystem_error);
  }
  WriteLogLine(paths, "mods: " + std::to_string(applied) + " of " +
                          std::to_string(swaps.size()) + " files in place");
  return true;
}

}  // namespace ronux::studio7
