#ifndef RONUX_RUNTIME_HTTP_CLIENT_POLICY_H_
#define RONUX_RUNTIME_HTTP_CLIENT_POLICY_H_

#include <string>
#include <string_view>

namespace ronux {
namespace runtime {

bool MergeHttpClientSettingsOverrides(std::string_view base_json,
                                      std::string* merged_json,
                                      std::string* error);

}  // namespace runtime
}  // namespace ronux

#endif  // RONUX_RUNTIME_HTTP_CLIENT_POLICY_H_
