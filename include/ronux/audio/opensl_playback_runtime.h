#ifndef RONUX_AUDIO_OPENSL_PLAYBACK_RUNTIME_H_
#define RONUX_AUDIO_OPENSL_PLAYBACK_RUNTIME_H_

#include <cstdint>

#include "ronux/audio/opensl_runtime_abi.h"

#if defined(__GNUC__) || defined(__clang__)
#define RONUX_OPENSL_EXPORT __attribute__((visibility("default")))
#else
#define RONUX_OPENSL_EXPORT
#endif

struct RonuxOpenSlRuntimeStats {
  std::uint64_t submitted_buffers;
  std::uint64_t consumed_buffers;
  std::uint64_t clean_player_shutdowns;
};

extern "C" {

#if !defined(RONUX_USE_SYSTEM_OPENSL_HEADERS)
extern RONUX_OPENSL_EXPORT const
    ronux::audio::opensl_abi::InterfaceId SL_IID_ANDROIDCONFIGURATION;
extern RONUX_OPENSL_EXPORT const
    ronux::audio::opensl_abi::InterfaceId SL_IID_ANDROIDSIMPLEBUFFERQUEUE;
extern RONUX_OPENSL_EXPORT const
    ronux::audio::opensl_abi::InterfaceId SL_IID_BUFFERQUEUE;
extern RONUX_OPENSL_EXPORT const
    ronux::audio::opensl_abi::InterfaceId SL_IID_ENGINE;
extern RONUX_OPENSL_EXPORT const
    ronux::audio::opensl_abi::InterfaceId SL_IID_PLAY;
extern RONUX_OPENSL_EXPORT const
    ronux::audio::opensl_abi::InterfaceId SL_IID_RECORD;
extern RONUX_OPENSL_EXPORT const
    ronux::audio::opensl_abi::InterfaceId SL_IID_VOLUME;

RONUX_OPENSL_EXPORT ronux::audio::opensl_abi::Result
RONUX_OPENSL_API_ENTRY slCreateEngine(
    ronux::audio::opensl_abi::Object* engine,
    ronux::audio::opensl_abi::Uint32 num_options,
    const ronux::audio::opensl_abi::EngineOption* options,
    ronux::audio::opensl_abi::Uint32 num_interfaces,
    const ronux::audio::opensl_abi::InterfaceId* interface_ids,
    const ronux::audio::opensl_abi::Boolean* interface_required);
#endif

RONUX_OPENSL_EXPORT ronux::audio::opensl_abi::Result
ronuxOpenSlGetRuntimeStats(RonuxOpenSlRuntimeStats* stats,
                              std::uint32_t stats_size);

}  // extern "C"

#endif  // RONUX_AUDIO_OPENSL_PLAYBACK_RUNTIME_H_
