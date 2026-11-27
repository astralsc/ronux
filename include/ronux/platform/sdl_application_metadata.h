#ifndef RONUX_PLATFORM_SDL_APPLICATION_METADATA_H_
#define RONUX_PLATFORM_SDL_APPLICATION_METADATA_H_

#include "ronux/status.h"

namespace ronux {
namespace platform {

inline constexpr char kRonuxApplicationName[] = "Ronux";
inline constexpr char kRonuxApplicationIdentifier[] =
    "space.bigrat.ronux";

Status ConfigureSdlApplicationMetadata();

}  // namespace platform
}  // namespace ronux

#endif  // RONUX_PLATFORM_SDL_APPLICATION_METADATA_H_
