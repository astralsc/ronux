#include "studio7/studio7_config.h"

#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

#include <cctype>
#include <cstdio>
#include <fstream>
#include <utility>
#include <vector>

namespace ronux::studio7 {
namespace {

std::string Trim(std::string_view value) {
  std::size_t first = 0;
  std::size_t last = value.size();
  while (first < last && std::isspace(static_cast<unsigned char>(value[first]))) {
    ++first;
  }
  while (last > first &&
         std::isspace(static_cast<unsigned char>(value[last - 1]))) {
    --last;
  }
  return std::string(value.substr(first, last - first));
}

std::string Unquote(std::string_view value) {
  const std::string trimmed = Trim(value);
  if (trimmed.size() >= 2 &&
      ((trimmed.front() == '"' && trimmed.back() == '"') ||
       (trimmed.front() == '\'' && trimmed.back() == '\''))) {
    return trimmed.substr(1, trimmed.size() - 2);
  }
  return trimmed;
}

bool ParseBoolean(std::string_view value, bool fallback) {
  const std::string text = Trim(value);
  if (text == "true" || text == "yes" || text == "on" || text == "1") {
    return true;
  }
  if (text == "false" || text == "no" || text == "off" || text == "0") {
    return false;
  }
  return fallback;
}

std::string Quote(const std::string& value) {
  std::string quoted = "\"";
  for (const char character : value) {
    if (character == '\\' || character == '"') quoted.push_back('\\');
    quoted.push_back(character);
  }
  quoted.push_back('"');
  return quoted;
}

}  // namespace

StudioConfig DefaultStudioConfig() { return StudioConfig{}; }

bool IsSupportedRenderer(std::string_view renderer) {
  return renderer == "auto" || renderer == "vulkan" || renderer == "opengl";
}

StudioConfig LoadStudioConfig(const StudioPaths& paths, std::string* error) {
  StudioConfig config = DefaultStudioConfig();
  std::ifstream input(paths.config_file);
  if (!input.is_open()) return config;

  std::vector<std::string> section_stack;
  std::string line;
  while (std::getline(input, line)) {
    if (!line.empty() && line.back() == '\r') line.pop_back();
    const std::size_t first = line.find_first_not_of(" \t");
    if (first == std::string::npos || line[first] == '#') continue;
    const std::size_t colon = line.find(':', first);
    if (colon == std::string::npos) continue;

    const std::string key = Trim(std::string_view(line).substr(first, colon - first));
    std::string value = Trim(std::string_view(line).substr(colon + 1));
    const std::size_t comment = value.find(" #");
    if (comment != std::string::npos) value = Trim(std::string_view(value).substr(0, comment));
    const bool is_section = value.empty();
    const std::size_t indent = first;

    while (section_stack.size() > indent / 2) section_stack.pop_back();
    std::string full_key = key;
    for (const std::string& section : section_stack) {
      full_key = section + "." + full_key;
    }
    if (is_section) {
      section_stack.push_back(key);
      continue;
    }
    const std::string text = Unquote(value);
    if (full_key == "version") {
      config.version = std::atoi(text.c_str());
    } else if (full_key == "updates.automatic") {
      config.automatic_updates = ParseBoolean(text, true);
    } else if (full_key == "links.register") {
      config.register_links = ParseBoolean(text, false);
    } else if (full_key == "wine.binary") {
      config.wine_binary = text.empty() ? "auto" : text;
    } else if (full_key == "wine.prefix") {
      config.wine_prefix = text.empty() ? "auto" : text;
    } else if (full_key == "wine.renderer") {
      config.renderer = IsSupportedRenderer(text) ? text : "auto";
    } else if (full_key == "wine.debug") {
      config.wine_debug = text.empty() ? "-all" : text;
    } else if (full_key == "mods.arrow") {
      config.arrow_cursor = text;
    } else if (full_key == "mods.hand") {
      config.hand_cursor = text;
    } else if (full_key == "mods.font") {
      config.font = text;
    } else if (full_key == "mods.icon") {
      config.icon = text;
    }
  }
  return config;
}

bool SaveStudioConfig(const StudioPaths& paths, const StudioConfig& config,
                      std::string* error) {
  std::error_code filesystem_error;
  std::filesystem::create_directories(paths.config_file.parent_path(),
                                      filesystem_error);
  if (filesystem_error) {
    if (error != nullptr) {
      *error = "cannot create config directory: " + filesystem_error.message();
    }
    return false;
  }

  const int descriptor =
      open(paths.config_file.c_str(),
           O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC | O_NOFOLLOW, 0600);
  if (descriptor < 0) {
    if (error != nullptr) *error = "cannot open Ronux Studio configuration";
    return false;
  }
  FILE* file = fdopen(descriptor, "w");
  if (file == nullptr) {
    close(descriptor);
    if (error != nullptr) *error = "cannot write Ronux Studio configuration";
    return false;
  }
  std::fprintf(file,
               "# Ronux Studio for Linux configuration.\n"
               "# Managed by the launcher; edits are kept on save.\n"
               "version: 1\n\n"
               "updates:\n"
               "  automatic: %s\n\n"
               "links:\n"
               "  register: %s\n\n"
               "wine:\n"
               "  binary: %s\n"
               "  prefix: %s\n"
               "  renderer: %s\n"
               "  debug: %s\n\n"
               "mods:\n"
               "  arrow: %s\n"
               "  hand: %s\n"
               "  font: %s\n"
               "  icon: %s\n",
               config.automatic_updates ? "true" : "false",
               config.register_links ? "true" : "false",
               Quote(config.wine_binary.empty() ? "auto" : config.wine_binary)
                   .c_str(),
               Quote(config.wine_prefix.empty() ? "auto" : config.wine_prefix)
                   .c_str(),
               Quote(IsSupportedRenderer(config.renderer) ? config.renderer
                                                          : "auto")
                   .c_str(),
               Quote(config.wine_debug).c_str(), Quote(config.arrow_cursor).c_str(),
               Quote(config.hand_cursor).c_str(), Quote(config.font).c_str(),
               Quote(config.icon).c_str());
  const bool ok = std::fclose(file) == 0;
  if (!ok && error != nullptr) *error = "cannot flush Ronux Studio configuration";
  return ok;
}

}  // namespace ronux::studio7
