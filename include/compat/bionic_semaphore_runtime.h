#ifndef RONUX_COMPAT_BIONIC_SEMAPHORE_RUNTIME_H_
#define RONUX_COMPAT_BIONIC_SEMAPHORE_RUNTIME_H_

#include <semaphore.h>

extern "C" {

int ronux_bionic_sem_init(sem_t* semaphore, int process_shared,
                             unsigned int value);
int ronux_bionic_sem_destroy(sem_t* semaphore);
int ronux_bionic_sem_wait(sem_t* semaphore);
int ronux_bionic_sem_post(sem_t* semaphore);

}  // extern "C"

#endif  // RONUX_COMPAT_BIONIC_SEMAPHORE_RUNTIME_H_
