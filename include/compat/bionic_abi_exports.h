#ifndef RONUX_COMPAT_BIONIC_ABI_EXPORTS_H_
#define RONUX_COMPAT_BIONIC_ABI_EXPORTS_H_

#include <dlfcn.h>
#include <link.h>
#include <pthread.h>
#include <sys/types.h>
#include <time.h>

#include <cstdarg>
#include <cstddef>
#include <cstdint>
#include <cstdio>

#include "compat/bionic_stdio_runtime.h"

extern volatile uintptr_t g_ronux_abort_libroblox_base;

extern "C" {
int ronux_system_property_get(const char* name, char* value);
void ronux_import_trace_once(const char* what, const char* question, const char* answer,
                                const void* caller);
unsigned long ronux_traced_getauxval(unsigned long type);
long ronux_traced_sysconf(int name);
void ronux_set_traced_dl_iterate_phdr(void* real);
int ronux_traced_dl_iterate_phdr(int (*callback)(dl_phdr_info*, size_t, void*), void* data);
int ronux_traced_dladdr(const void* address, Dl_info* info);
}

namespace ronux::compat {

void SetLegacyBionicDiagnosticsEnabled(bool enabled);

}  // namespace ronux::compat

using RonuxBionicMutexAttr = int64_t;

struct RonuxBionicPthreadAttr {
  std::uint32_t flags;
  void* stack_base;
  std::size_t stack_size;
  std::size_t guard_size;
  std::int32_t sched_policy;
  std::int32_t sched_priority;
  char reserved[16];
};
static_assert(sizeof(RonuxBionicPthreadAttr) == 56);

inline constexpr std::uint32_t kRonuxBionicAttrFlagDetached = 0x1;
inline constexpr std::uint32_t kRonuxBionicAttrFlagUserStack = 0x2;

extern "C" {

void ronux_set_current_jni_env(void* env);
void* ronux_get_current_jni_env();

[[noreturn]] void ronux_abort();
int __system_property_get(const char* name, char* value);

void* __memcpy_chk(void* dst, const void* src, size_t count, size_t dst_len);
char* __strcpy_chk(char* dst, const char* src, size_t dst_len);
int __vsprintf_chk(char* dst, int flags, size_t dst_len, const char* format,
                   va_list args);
int __vsnprintf_chk(char* dst, size_t count, int flags, size_t dst_len,
                    const char* format, va_list args);
ssize_t __read_chk(int fd, void* buf, size_t count, size_t buf_len);

int ronux_pthread_condattr_init(pthread_condattr_t* attr);
int ronux_pthread_condattr_destroy(pthread_condattr_t* attr);
int ronux_pthread_condattr_setclock(pthread_condattr_t* attr,
                                       clockid_t clock_id);
int ronux_pthread_cond_init(pthread_cond_t* cond,
                               const pthread_condattr_t* attr);
int ronux_pthread_cond_destroy(pthread_cond_t* cond);
int ronux_pthread_cond_signal(pthread_cond_t* cond);
int ronux_pthread_cond_broadcast(pthread_cond_t* cond);
int ronux_pthread_cond_wait(pthread_cond_t* cond, pthread_mutex_t* mutex);
int ronux_pthread_cond_timedwait(pthread_cond_t* cond,
                                    pthread_mutex_t* mutex,
                                    const timespec* abstime);
int ronux_pthread_mutexattr_init(RonuxBionicMutexAttr* attr);
int ronux_pthread_mutexattr_destroy(RonuxBionicMutexAttr* attr);
int ronux_pthread_mutexattr_settype(RonuxBionicMutexAttr* attr, int type);
int ronux_pthread_mutex_init(pthread_mutex_t* mutex,
                                const RonuxBionicMutexAttr* attr);
int ronux_pthread_mutex_destroy(pthread_mutex_t* mutex);
int ronux_pthread_mutex_lock(pthread_mutex_t* mutex);
int ronux_pthread_mutex_trylock(pthread_mutex_t* mutex);
int ronux_pthread_mutex_unlock(pthread_mutex_t* mutex);
int ronux_pthread_once(pthread_once_t* once_control,
                          void (*init_routine)(void));
int ronux_pthread_spin_init(pthread_spinlock_t* lock, int pshared);
int ronux_pthread_spin_destroy(pthread_spinlock_t* lock);
int ronux_pthread_spin_lock(pthread_spinlock_t* lock);
int ronux_pthread_spin_trylock(pthread_spinlock_t* lock);
int ronux_pthread_spin_unlock(pthread_spinlock_t* lock);
int ronux_pthread_barrier_init(pthread_barrier_t* barrier,
                                  const pthread_barrierattr_t* attr,
                                  unsigned count);
int ronux_pthread_barrier_destroy(pthread_barrier_t* barrier);
int ronux_pthread_barrier_wait(pthread_barrier_t* barrier);

int ronux_pthread_attr_init(RonuxBionicPthreadAttr* attr);
int ronux_pthread_attr_destroy(RonuxBionicPthreadAttr* attr);
int ronux_pthread_attr_setstacksize(RonuxBionicPthreadAttr* attr,
                                       size_t stack_size);
int ronux_pthread_attr_setdetachstate(RonuxBionicPthreadAttr* attr,
                                         int detach_state);
int ronux_pthread_attr_setschedparam(RonuxBionicPthreadAttr* attr,
                                        const struct sched_param* parameters);
int ronux_pthread_getattr_np(pthread_t thread,
                                RonuxBionicPthreadAttr* attr);
int ronux_pthread_attr_getstack(const RonuxBionicPthreadAttr* attr,
                                   void** stack_base, size_t* stack_size);

extern void* ronux_gameactivity_on_start_native;
extern void* ronux_gameactivity_on_resume_native;
extern void* ronux_gameactivity_on_surface_created_native;
extern void* ronux_gameactivity_on_surface_changed_native;
extern void* ronux_gameactivity_on_surface_redraw_needed_native;

}  // extern "C"

#endif  // RONUX_COMPAT_BIONIC_ABI_EXPORTS_H_
