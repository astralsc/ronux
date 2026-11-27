#ifndef RONUX_RUNTIME_ROBLOX_FULLSCREEN_RUNTIME_BRIDGE_INTERNAL_H_
#define RONUX_RUNTIME_ROBLOX_FULLSCREEN_RUNTIME_BRIDGE_INTERNAL_H_

#include <cstddef>
#include <cstdint>

namespace ronux {
namespace runtime {
namespace internal {

bool HasExpectedFullscreenSetterContract(const std::uint8_t* code,
                                         std::size_t size);

}  // namespace internal
}  // namespace runtime
}  // namespace ronux

#endif  // RONUX_RUNTIME_ROBLOX_FULLSCREEN_RUNTIME_BRIDGE_INTERNAL_H_
