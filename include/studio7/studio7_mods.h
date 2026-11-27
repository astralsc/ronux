#ifndef RONUX_STUDIO7_MODS_H_
#define RONUX_STUDIO7_MODS_H_

#include <filesystem>
#include <string>
#include <string_view>

#include "studio7/studio7_config.h"
#include "studio7/studio7_paths.h"

namespace ronux::studio7 {

// Applies configured cursor/font replacements and the user's Mods folder to
// a prepared Studio version. Replaced files are saved under .s7keep and can
// be restored with UndoStudioMods.
bool ApplyStudioMods(const StudioPaths& paths, const StudioConfig& config,
                     std::string_view version, std::string* error);

bool UndoStudioMods(const StudioPaths& paths, std::string_view version,
                    std::string* error);

bool IsSupportedModFile(const std::filesystem::path& file);

}  // namespace ronux::studio7

#endif  // RONUX_STUDIO7_MODS_H_
