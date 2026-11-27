#ifndef RONUX_COMPAT_BIONIC_LARGE_FILE_RUNTIME_H_
#define RONUX_COMPAT_BIONIC_LARGE_FILE_RUNTIME_H_

#include <sys/types.h>

#include <cstddef>
#include <cstdint>

namespace ronux::compat {

using BionicOff64 = int64_t;

ssize_t BionicPread64(int fd, void* buffer, size_t count,
                      BionicOff64 offset) noexcept;
ssize_t BionicPwrite64(int fd, const void* buffer, size_t count,
                       BionicOff64 offset) noexcept;
BionicOff64 BionicLseek64(int fd, BionicOff64 offset, int whence) noexcept;

}  // namespace ronux::compat

extern "C" {

ssize_t ronux_bionic_pread64(int fd, void* buffer, size_t count,
                                ronux::compat::BionicOff64 offset);
ssize_t ronux_bionic_pwrite64(int fd, const void* buffer, size_t count,
                                 ronux::compat::BionicOff64 offset);
ronux::compat::BionicOff64
ronux_bionic_lseek64(int fd, ronux::compat::BionicOff64 offset,
                        int whence);

}  // extern "C"

#endif  // RONUX_COMPAT_BIONIC_LARGE_FILE_RUNTIME_H_
