#ifndef RONUX_COMPAT_BIONIC_PTHREAD_CREATE_RUNTIME_H_
#define RONUX_COMPAT_BIONIC_PTHREAD_CREATE_RUNTIME_H_

#include <pthread.h>
#include <sched.h>
#include <sys/types.h>

#include <cstddef>

namespace ronux::compat {

using NativeThreadInitializer = void (*)();

inline constexpr size_t kBionicLp64DefaultThreadStackSize =
    (1U * 1024U * 1024U) - (32U * 1024U);
static_assert(kBionicLp64DefaultThreadStackSize == 1015808U);

inline constexpr size_t kBionicLp64FallbackThreadStackSize = 2U * 1024U * 1024U;

void ConfigureBionicPthreadThreadInitializer(
    NativeThreadInitializer initializer) noexcept;

}  // namespace ronux::compat

struct RonuxBionicPthreadAttr;

extern "C" int ronux_bionic_pthread_create(
    pthread_t* thread, const RonuxBionicPthreadAttr* attr,
    void* (*start_routine)(void*), void* argument);

extern "C" int ronux_bionic_pthread_setschedparam(
    pthread_t thread, int policy, const struct sched_param* parameters);
extern "C" int ronux_bionic_sched_setscheduler(
    pid_t tid, int policy, const struct sched_param* parameters);

#endif  // RONUX_COMPAT_BIONIC_PTHREAD_CREATE_RUNTIME_H_
