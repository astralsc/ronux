#ifndef RONUX_COMPAT_BIONIC_ATFORK_RUNTIME_H_
#define RONUX_COMPAT_BIONIC_ATFORK_RUNTIME_H_

namespace ronux::compat {

using BionicAtForkCallback = void (*)(void);

int RegisterBionicAtFork(BionicAtForkCallback prepare,
                         BionicAtForkCallback parent,
                         BionicAtForkCallback child, void* dso_handle) noexcept;

}  // namespace ronux::compat

extern "C" {

int ronux_bionic_register_atfork(
    ronux::compat::BionicAtForkCallback prepare,
    ronux::compat::BionicAtForkCallback parent,
    ronux::compat::BionicAtForkCallback child, void* dso_handle);

}  // extern "C"

#endif  // RONUX_COMPAT_BIONIC_ATFORK_RUNTIME_H_
