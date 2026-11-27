#include "studio7/studio7_manifest.h"

#include <algorithm>
#include <array>
#include <charconv>
#include <cctype>
#include <string>
#include <vector>

namespace ronux::studio7 {
namespace {

struct FolderMapping {
  const char* package;
  const char* folder;
};

constexpr FolderMapping kFolders[] = {
    {"RobloxStudio.zip", ""},
    {"Libraries.zip", ""},
    {"LibrariesQt5.zip", ""},
    {"redist.zip", ""},
    {"WebView2.zip", ""},
    {"WebView2RuntimeInstaller.zip", "WebView2RuntimeInstaller"},
    {"ApplicationConfig.zip", "ApplicationConfig"},
    {"BuiltInPlugins.zip", "BuiltInPlugins"},
    {"BuiltInStandalonePlugins.zip", "BuiltInStandalonePlugins"},
    {"Plugins.zip", "Plugins"},
    {"Qml.zip", "Qml"},
    {"StudioFonts.zip", "StudioFonts"},
    {"shaders.zip", "shaders"},
    {"ssl.zip", "ssl"},
    {"content-avatar.zip", "content/avatar"},
    {"content-configs.zip", "content/configs"},
    {"content-fonts.zip", "content/fonts"},
    {"content-models.zip", "content/models"},
    {"content-qt_translations.zip", "content/qt_translations"},
    {"content-sky.zip", "content/sky"},
    {"content-sounds.zip", "content/sounds"},
    {"content-studio_svg_textures.zip", "content/studio_svg_textures"},
    {"content-api-docs.zip", "content/api_docs"},
    {"content-textures2.zip", "content/textures"},
    {"content-textures3.zip", "PlatformContent/pc/textures"},
    {"content-terrain.zip", "PlatformContent/pc/terrain"},
    {"content-platform-fonts.zip", "PlatformContent/pc/fonts"},
    {"content-platform-dictionaries.zip",
     "PlatformContent/pc/shared_compression_dictionaries"},
    {"extracontent-scripts.zip", "ExtraContent/scripts"},
    {"extracontent-luapackages.zip", "ExtraContent/LuaPackages"},
    {"extracontent-translations.zip", "ExtraContent/translations"},
    {"extracontent-models.zip", "ExtraContent/models"},
    {"extracontent-textures.zip", "ExtraContent/textures"},
    {"extracontent-places.zip", "ExtraContent/places"},
    {"studiocontent-models.zip", "StudioContent/models"},
    {"studiocontent-textures.zip", "StudioContent/textures"},
};

bool EqualsIgnoreCase(std::string_view left, std::string_view right) {
  return left.size() == right.size() &&
         std::equal(left.begin(), left.end(), right.begin(),
                    [](char first, char second) {
                      return std::tolower(static_cast<unsigned char>(first)) ==
                             std::tolower(static_cast<unsigned char>(second));
                    });
}

bool ParseUnsigned(std::string_view text, std::uint64_t* value) {
  if (text.empty()) return false;
  const char* begin = text.data();
  const char* end = begin + text.size();
  const auto parsed = std::from_chars(begin, end, *value);
  return parsed.ec == std::errc{} && parsed.ptr == end;
}

bool IsMd5(std::string_view value) {
  if (value.size() != 32) return false;
  return std::all_of(value.begin(), value.end(), [](char character) {
    return std::isxdigit(static_cast<unsigned char>(character)) != 0;
  });
}

}  // namespace

bool ParseStudioManifest(std::string_view text,
                         std::vector<StudioPackage>* packages,
                         std::string* error) {
  if (packages == nullptr) {
    if (error != nullptr) *error = "no manifest output supplied";
    return false;
  }
  packages->clear();
  std::vector<std::string> fields;
  std::size_t position = 0;
  while (position < text.size()) {
    std::size_t end = text.find('\n', position);
    if (end == std::string_view::npos) end = text.size();
    std::string field(text.substr(position, end - position));
    if (!field.empty() && field.back() == '\r') field.pop_back();
    if (!field.empty()) fields.push_back(field);
    position = end + 1;
  }

  if (fields.empty() || fields.front() != "v0") {
    if (error != nullptr) *error = "Roblox's file list has an unknown format";
    return false;
  }
  if ((fields.size() - 1) % 4 != 0) {
    if (error != nullptr) *error = "Roblox's file list is incomplete";
    return false;
  }
  for (std::size_t index = 1; index < fields.size(); index += 4) {
    StudioPackage package;
    package.name = fields[index];
    package.md5 = fields[index + 1];
    std::transform(package.md5.begin(), package.md5.end(), package.md5.begin(),
                   [](char character) {
                     return static_cast<char>(
                         std::tolower(static_cast<unsigned char>(character)));
                   });
    if (package.name.empty() || package.name.find('/') != std::string::npos ||
        !IsMd5(package.md5) ||
        !ParseUnsigned(fields[index + 2], &package.packed) ||
        !ParseUnsigned(fields[index + 3], &package.unpacked)) {
      if (error != nullptr) {
        *error = "Roblox's file list contains an invalid package";
      }
      packages->clear();
      return false;
    }
    packages->push_back(std::move(package));
  }
  return !packages->empty();
}

bool PackageTargetFolder(std::string_view package, std::string* folder) {
  for (const FolderMapping& mapping : kFolders) {
    if (EqualsIgnoreCase(package, mapping.package)) {
      if (folder != nullptr) *folder = mapping.folder;
      return true;
    }
  }
  return false;
}

}  // namespace ronux::studio7
