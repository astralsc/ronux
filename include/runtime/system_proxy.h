#ifndef RONUX_RUNTIME_SYSTEM_PROXY_H_
#define RONUX_RUNTIME_SYSTEM_PROXY_H_

#include <optional>
#include <string>
#include <vector>

#include "runtime/runtime_config.h"

namespace ronux {
namespace runtime {

struct SystemProxyResult {
  std::optional<NetworkProxyConfig> proxy;
  std::string error;

  explicit operator bool() const { return error.empty(); }
};

SystemProxyResult SelectSystemProxy(
    const std::vector<std::string>& candidates);

SystemProxyResult ResolveSystemProxy();

}  // namespace runtime
}  // namespace ronux

#endif  // RONUX_RUNTIME_SYSTEM_PROXY_H_
