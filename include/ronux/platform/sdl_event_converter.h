#ifndef RONUX_PLATFORM_SDL_EVENT_CONVERTER_H_
#define RONUX_PLATFORM_SDL_EVENT_CONVERTER_H_

#include <SDL3/SDL_events.h>
#include <SDL3/SDL_video.h>

#include "ronux/platform/platform_runtime.h"

namespace ronux {
namespace platform {

bool ConvertSdlEvent(SDL_Window* window, const SDL_Event& source,
                     PlatformEvent* destination,
                     bool relative_mouse_mode = false);

}  // namespace platform
}  // namespace ronux

#endif  // RONUX_PLATFORM_SDL_EVENT_CONVERTER_H_
