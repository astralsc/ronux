#ifndef RONUX_STUDIO7_LINKS_H_
#define RONUX_STUDIO7_LINKS_H_

#include <string>

#include "studio7/studio7_paths.h"
#include "studio7/studio7_state.h"

namespace ronux::studio7 {

inline constexpr char kStudioAuthScheme[] = "x-scheme-handler/roblox-studio";
inline constexpr char kStudioGameScheme[] =
    "x-scheme-handler/roblox-studio-auth";

// Registers or restores the roblox-studio: and roblox-studio-auth: handlers
// through xdg-mime. Previous handlers are saved in Ronux Studio's state file so
// they can be handed back when the setting is turned off.
bool SetStudioSchemeLinks(const StudioPaths& paths, StudioState* state,
                          bool enabled, std::string* error);

bool StudioSchemeLinksEnabled(const StudioState& state);

}  // namespace ronux::studio7

#endif  // RONUX_STUDIO7_LINKS_H_
