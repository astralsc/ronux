#ifndef RONUX_COMPAT_BIONIC_DNS_RUNTIME_H_
#define RONUX_COMPAT_BIONIC_DNS_RUNTIME_H_

#include <netdb.h>
#include <sys/socket.h>

#include <cstdint>
#include <string_view>

namespace ronux {
namespace compat {

struct BionicAddressInfo {
  int ai_flags = 0;
  int ai_family = 0;
  int ai_socktype = 0;
  int ai_protocol = 0;
  socklen_t ai_addrlen = 0;
  char* ai_canonname = nullptr;
  sockaddr* ai_addr = nullptr;
  BionicAddressInfo* ai_next = nullptr;
};

constexpr int kBionicAddressInfoNameNotFound = 8;

bool IsBlockedCrashReportUploadHost(std::string_view host) noexcept;

int BionicGetAddressInfo(const char* node, const char* service,
                         const BionicAddressInfo* hints,
                         BionicAddressInfo** result) noexcept;
void BionicFreeAddressInfo(BionicAddressInfo* info) noexcept;
hostent* BionicGetHostByName(const char* name) noexcept;

}  // namespace compat
}  // namespace ronux

extern "C" {

int ronux_bionic_getaddrinfo(
    const char* node, const char* service,
    const ronux::compat::BionicAddressInfo* hints,
    ronux::compat::BionicAddressInfo** result);
void ronux_bionic_freeaddrinfo(ronux::compat::BionicAddressInfo* info);
hostent* ronux_bionic_gethostbyname(const char* name);

}  // extern "C"

#endif  // RONUX_COMPAT_BIONIC_DNS_RUNTIME_H_
