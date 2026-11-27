#ifndef RONUX_STUDIO7_MANIFEST_H_
#define RONUX_STUDIO7_MANIFEST_H_

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace ronux::studio7 {

struct StudioPackage {
  std::string name;
  std::string md5;
  std::uint64_t packed = 0;
  std::uint64_t unpacked = 0;
};

// Roblox's rbxPkgManifest.txt begins with "v0" and then four lines per
// package: file name, MD5 of the compressed file, packed size, unpacked size.
bool ParseStudioManifest(std::string_view text,
                         std::vector<StudioPackage>* packages,
                         std::string* error = nullptr);

// Returns the folder a package is extracted into, relative to a Studio
// version folder. An empty result means Ronux Studio does not know the package.
bool PackageTargetFolder(std::string_view package, std::string* folder);

}  // namespace ronux::studio7

#endif  // RONUX_STUDIO7_MANIFEST_H_
