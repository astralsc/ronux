#ifndef RONUX_AUDIO_FMOD_JNI_AUDIO_BRIDGE_H_
#define RONUX_AUDIO_FMOD_JNI_AUDIO_BRIDGE_H_

#include "ronux/status.h"

namespace jnivm {
class VM;
}  // namespace jnivm

namespace ronux::audio {

Status InstallFmodJniAudioBridge(jnivm::VM* vm);

Status ShutdownFmodJniAudioBridge(jnivm::VM* vm);

}  // namespace ronux::audio

#endif  // RONUX_AUDIO_FMOD_JNI_AUDIO_BRIDGE_H_
