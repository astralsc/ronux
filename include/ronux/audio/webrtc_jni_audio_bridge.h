#ifndef RONUX_AUDIO_WEBRTC_JNI_AUDIO_BRIDGE_H_
#define RONUX_AUDIO_WEBRTC_JNI_AUDIO_BRIDGE_H_

#include "ronux/status.h"

namespace jnivm {
class VM;
}

namespace ronux::audio {

Status InstallWebRtcJniAudioBridge(jnivm::VM* vm);
Status ShutdownWebRtcJniAudioBridge(jnivm::VM* vm);

}  // namespace ronux::audio

#endif  // RONUX_AUDIO_WEBRTC_JNI_AUDIO_BRIDGE_H_
