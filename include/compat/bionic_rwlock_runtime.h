#ifndef RONUX_COMPAT_BIONIC_RWLOCK_RUNTIME_H_
#define RONUX_COMPAT_BIONIC_RWLOCK_RUNTIME_H_

#include <pthread.h>

extern "C" {

int ronux_bionic_pthread_rwlock_init(pthread_rwlock_t* rwlock,
                                        const pthread_rwlockattr_t* attr);
int ronux_bionic_pthread_rwlock_destroy(pthread_rwlock_t* rwlock);
int ronux_bionic_pthread_rwlock_rdlock(pthread_rwlock_t* rwlock);
int ronux_bionic_pthread_rwlock_wrlock(pthread_rwlock_t* rwlock);
int ronux_bionic_pthread_rwlock_unlock(pthread_rwlock_t* rwlock);

}  // extern "C"

#endif  // RONUX_COMPAT_BIONIC_RWLOCK_RUNTIME_H_
