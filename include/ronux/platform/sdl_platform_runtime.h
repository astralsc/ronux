#ifndef RONUX_PLATFORM_SDL_PLATFORM_RUNTIME_H_
#define RONUX_PLATFORM_SDL_PLATFORM_RUNTIME_H_

#include <memory>

#include "ronux/platform/platform_runtime.h"

namespace ronux {
namespace platform {

std::unique_ptr<PlatformRuntime> CreateSdlPlatformRuntime();

}  // namespace platform
}  // namespace ronux

#endif  // RONUX_PLATFORM_SDL_PLATFORM_RUNTIME_H_
