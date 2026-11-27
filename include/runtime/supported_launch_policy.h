#ifndef RONUX_RUNTIME_SUPPORTED_LAUNCH_POLICY_H_
#define RONUX_RUNTIME_SUPPORTED_LAUNCH_POLICY_H_

#include <string>

namespace ronux {
namespace runtime {

bool ApplySupportedLaunchPolicy(bool interactive, std::string* error = nullptr);

}  // namespace runtime
}  // namespace ronux

#endif  // RONUX_RUNTIME_SUPPORTED_LAUNCH_POLICY_H_
