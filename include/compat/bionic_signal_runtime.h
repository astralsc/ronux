#ifndef RONUX_COMPAT_BIONIC_SIGNAL_RUNTIME_H_
#define RONUX_COMPAT_BIONIC_SIGNAL_RUNTIME_H_

#include <signal.h>

#include <cstdint>

namespace ronux::compat {

struct BionicSigaction {
  int flags = 0;
  int padding = 0;
  union {
    void (*handler)(int);
    void (*action)(int, siginfo_t*, void*);
  } callback{};
  std::uint64_t mask = 0;
  void (*restorer)() = nullptr;
};

static_assert(sizeof(BionicSigaction) == 32,
              "Android x86-64 sigaction ABI changed");

int BionicSigactionCall(int signal_number, const BionicSigaction* action,
                        BionicSigaction* old_action) noexcept;

}  // namespace ronux::compat

extern "C" int ronux_bionic_sigaction(
    int signal_number, const ronux::compat::BionicSigaction* action,
    ronux::compat::BionicSigaction* old_action);

#endif  // RONUX_COMPAT_BIONIC_SIGNAL_RUNTIME_H_
