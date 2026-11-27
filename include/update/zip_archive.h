#ifndef RONUX_UPDATE_ZIP_ARCHIVE_H_
#define RONUX_UPDATE_ZIP_ARCHIVE_H_

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

namespace ronux::update {

struct ZipEntry {
  std::string name;
  std::uint64_t uncompressed_size = 0;
  bool directory = false;
  bool symbolic_link = false;
  // Some Windows-generated archives contain a zero-length entry named "\\"
  // that represents the archive root. It is safe to skip, but it must remain
  // in the enumerated entry list so extraction can keep its cursor aligned.
  bool root_only = false;
};

struct ZipListResult {
  std::vector<ZipEntry> entries;
  std::string error;

  explicit operator bool() const { return error.empty(); }
};

struct ZipReadResult {
  std::string bytes;
  std::string error;

  explicit operator bool() const { return error.empty(); }
};

ZipListResult ListZipEntries(const std::filesystem::path& archive,
                             std::size_t maximum_entries = 100000);

ZipReadResult ReadZipEntry(const std::filesystem::path& archive,
                           std::string_view entry, std::size_t maximum_bytes);

bool ExtractZipEntry(const std::filesystem::path& archive,
                     std::string_view entry,
                     const std::filesystem::path& destination,
                     std::size_t maximum_bytes, std::string* error);

bool ExtractZipPrefix(const std::filesystem::path& archive,
                      std::string_view prefix,
                      const std::filesystem::path& destination,
                      std::size_t maximum_total_bytes,
                      std::size_t* extracted_files, std::string* error);

bool IsSafeArchivePath(std::string_view path);

}  // namespace ronux::update

#endif  // RONUX_UPDATE_ZIP_ARCHIVE_H_
