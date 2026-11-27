#ifndef RONUX_STUDIO7_CONFIG_H_
#define RONUX_STUDIO7_CONFIG_H_

#include <filesystem>
#include <string>
#include <string_view>

#include "studio7/studio7_paths.h"

namespace ronux::studio7 {

struct StudioConfig {
  int version = 1;
  bool automatic_updates = true;
  bool register_links = false;
  std::string wine_binary = "auto";
  std::string wine_prefix = "auto";
  std::string renderer = "auto";
  std::string wine_debug = "-all";
  std::string arrow_cursor;
  std::string hand_cursor;
  std::string font;
  std::string icon;
};

StudioConfig DefaultStudioConfig();

StudioConfig LoadStudioConfig(const StudioPaths& paths,
                              std::string* error = nullptr);

bool SaveStudioConfig(const StudioPaths& paths, const StudioConfig& config,
                      std::string* error = nullptr);

bool IsSupportedRenderer(std::string_view renderer);

}  // namespace ronux::studio7

#endif  // RONUX_STUDIO7_CONFIG_H_
