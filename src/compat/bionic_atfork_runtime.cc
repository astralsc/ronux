#include "compat/bionic_atfork_runtime.h"

#include <pthread.h>

namespace ronux::compat {

int RegisterBionicAtFork(BionicAtForkCallback prepare,
                         BionicAtForkCallback parent,
                         BionicAtForkCallback child,
                         void* dso_handle) noexcept {
  static_cast<void>(dso_handle);
  return pthread_atfork(prepare, parent, child);
}

}  // namespace ronux::compat

extern "C" int
ronux_bionic_register_atfork(ronux::compat::BionicAtForkCallback prepare,
                                ronux::compat::BionicAtForkCallback parent,
                                ronux::compat::BionicAtForkCallback child,
                                void* dso_handle) {
  return ronux::compat::RegisterBionicAtFork(prepare, parent, child,
                                                dso_handle);
}
