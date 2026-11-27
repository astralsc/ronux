#ifndef RONUX_PLATFORM_ANDROID_LOG_OBSERVER_H_
#define RONUX_PLATFORM_ANDROID_LOG_OBSERVER_H_

using RonuxAndroidLogObserver = void (*)(int priority, const char* tag,
                                            const char* message);

extern "C" void ronux_android_log_set_observer(
    RonuxAndroidLogObserver observer);

#endif  // RONUX_PLATFORM_ANDROID_LOG_OBSERVER_H_
