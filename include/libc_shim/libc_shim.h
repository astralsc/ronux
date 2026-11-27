#ifndef RONUX_LIBC_SHIM_LIBC_SHIM_H_
#define RONUX_LIBC_SHIM_LIBC_SHIM_H_

#include <cstdio>
#include <dirent.h>
#include <string>
#include <sys/stat.h>
#include <sys/statfs.h>
#include <sys/statvfs.h>
#include <sys/types.h>

namespace libc_shim {

using GuestAllocator = void* (*)(size_t);

enum class HostCaBundleStatus {
  kReady,
  kInvalidOverride,
  kUnavailable,
};

struct HostCaBundleResolution {
  HostCaBundleStatus status = HostCaBundleStatus::kUnavailable;
  std::string host_path;
  bool from_override = false;

  bool ok() const { return status == HostCaBundleStatus::kReady; }
};

void ConfigureGuestAllocator(GuestAllocator allocator) noexcept;

void Install();

HostCaBundleResolution ResolveHostCaBundle();

HostCaBundleResolution ConfigureHostCaBundlePathMappings();

const char* HostCaBundleStatusName(HostCaBundleStatus status);

std::string TranslatePath(const std::string& android_path);

void RegisterPathMapping(const std::string& android_prefix,
                         const std::string& host_prefix);

void ClearPathMappings();

}  // namespace libc_shim

extern "C" {
int ronux_open(const char* path, int flags, ...);
int ronux___open_2(const char* path, int flags);
FILE* ronux_fopen(const char* path, const char* mode);
int ronux_access(const char* path, int mode);
int ronux_stat(const char* path, struct stat* statbuf);
int ronux_lstat(const char* path, struct stat* statbuf);
int ronux_statvfs(const char* path, struct statvfs* statbuf);
int ronux_statfs(const char* path, struct statfs* statbuf);
int ronux_mkdir(const char* path, mode_t mode);
DIR* ronux_opendir(const char* path);
int ronux_rename(const char* old_path, const char* new_path);
int ronux_unlink(const char* path);
int ronux_rmdir(const char* path);
char* ronux_realpath(const char* path, char* resolved_path);
ssize_t ronux_readlink(const char* path, char* buf, size_t bufsiz);
ssize_t ronux___readlink_chk(const char* path, char* buf, size_t len,
                                size_t buf_len);
}

#endif  // RONUX_LIBC_SHIM_LIBC_SHIM_H_
