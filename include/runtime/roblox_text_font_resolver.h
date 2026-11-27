#ifndef RONUX_RUNTIME_ROBLOX_TEXT_FONT_RESOLVER_H_
#define RONUX_RUNTIME_ROBLOX_TEXT_FONT_RESOLVER_H_

#include <cstdint>
#include <string>

namespace ronux {
namespace runtime {

struct RobloxTextFontSelection {
  std::string primary_file;
  float size_scale = 0.795F;
  bool exact_mapping = false;
};

RobloxTextFontSelection ResolveRobloxTextFont(
    int32_t font, const std::string& asset_content_root);
RobloxTextFontSelection ResolveRobloxTextFont(int32_t font);

}  // namespace runtime
}  // namespace ronux

#endif  // RONUX_RUNTIME_ROBLOX_TEXT_FONT_RESOLVER_H_
