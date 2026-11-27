#ifndef RONUX_PLATFORM_SDL_WINDOW_ICON_H_
#define RONUX_PLATFORM_SDL_WINDOW_ICON_H_

#include "ronux/status.h"

struct SDL_Window;

namespace ronux {
namespace platform {

Status ApplySdlWindowIcon(SDL_Window* window);

}  // namespace platform
}  // namespace ronux

#endif  // RONUX_PLATFORM_SDL_WINDOW_ICON_H_
