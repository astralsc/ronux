#include "studio7/studio7_payload.h"

#include <curl/curl.h>
#include <openssl/evp.h>

#include <algorithm>
#include <array>
#include <cerrno>
#include <chrono>
#include <ctime>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "runtime/system_proxy.h"
#include "services/http_client.h"
#include "studio7/studio7_manifest.h"
#include "studio7/studio7_paths.h"
#include "update/http_download.h"
#include "update/zip_archive.h"

namespace ronux::studio7 {
namespace {

constexpr std::size_t kMaximumManifestBytes = 4U * 1024U * 1024U;
constexpr std::size_t kMaximumUnpackedBytes = 8ULL * 1024ULL * 1024ULL * 1024ULL;

struct CurlHandle {
  CURL* handle = nullptr;

  CurlHandle() : handle(curl_easy_init()) {}
  ~CurlHandle() {
    if (handle != nullptr) curl_easy_cleanup(handle);
  }
  CurlHandle(const CurlHandle&) = delete;
  CurlHandle& operator=(const CurlHandle&) = delete;

  explicit operator bool() const { return handle != nullptr; }
};

struct CurlSlist {
  curl_slist* list = nullptr;
  CurlSlist() = default;
  ~CurlSlist() {
    if (list != nullptr) curl_slist_free_all(list);
  }
  CurlSlist(const CurlSlist&) = delete;
  CurlSlist& operator=(const CurlSlist&) = delete;
};

struct FileWriter {
  FILE* file = nullptr;
  bool failed = false;
};

std::size_t WriteDownload(char* data, std::size_t size, std::size_t count,
                          void* opaque) {
  auto* writer = static_cast<FileWriter*>(opaque);
  if (writer == nullptr || writer->file == nullptr || data == nullptr) return 0;
  const std::size_t bytes = size * count;
  if (bytes == 0) return 0;
  if (std::fwrite(data, 1, bytes, writer->file) != bytes) {
    writer->failed = true;
    return 0;
  }
  return bytes;
}

int ReportProgress(void* opaque, curl_off_t expected, curl_off_t now,
                   curl_off_t, curl_off_t) {
  auto* progress = static_cast<const ProgressCallback*>(opaque);
  if (progress == nullptr || !*progress) return 0;
  const double fraction = expected > 0
                              ? std::min(1.0, static_cast<double>(now) /
                                                  static_cast<double>(expected))
                              : -1.0;
  (*progress)(fraction, "Downloading Roblox Studio...");
  return 0;
}

void SleepMilliseconds(long milliseconds) {
  if (milliseconds <= 0) return;
  timespec delay{milliseconds / 1000, (milliseconds % 1000) * 1000000L};
  while (nanosleep(&delay, &delay) != 0 && errno == EINTR) {
  }
}

bool TrustedUrl(const std::string& url, std::string* error) {
  static const std::vector<std::string> kAllowedHosts = {
      "clientsettingscdn.roblox.com", "setup.rbxcdn.com"};
  return ronux::update::IsTrustedHttpsUrl(url, kAllowedHosts, error);
}

std::string FetchStudioText(const std::string& url, std::string* error) {
  if (!TrustedUrl(url, error)) return {};
  services::CurlHttpClient client;
  services::HttpRequest request;
  request.url = url;
  request.maximum_body_bytes = kMaximumManifestBytes;
  request.timeout_ms = 20000;
  for (int attempt = 0; attempt < 3; ++attempt) {
    const services::HttpResponse response = client.Get(request);
    if (response.transport_ok && response.status_code == 200) {
      return response.body;
    }
    if (error != nullptr) {
      *error = response.error.empty()
                   ? "Roblox's server returned HTTP " +
                         std::to_string(response.status_code)
                   : response.error;
    }
    if (attempt < 2) SleepMilliseconds(700 * (attempt + 1));
  }
  return {};
}

std::string FileDigest(const std::filesystem::path& path,
                       std::string* error) {
  EVP_MD_CTX* context = EVP_MD_CTX_new();
  if (context == nullptr) {
    if (error != nullptr) *error = "cannot allocate a digest context";
    return {};
  }
  bool ok = EVP_DigestInit_ex(context, EVP_md5(), nullptr) == 1;
  std::array<unsigned char, EVP_MAX_MD_SIZE> digest{};
  unsigned int digest_size = 0;
  std::array<char, 128U * 1024U> buffer{};
  FILE* file = std::fopen(path.c_str(), "rb");
  if (file == nullptr) {
    ok = false;
  } else {
    while (ok) {
      const std::size_t bytes = std::fread(buffer.data(), 1, buffer.size(), file);
      if (bytes > 0 && EVP_DigestUpdate(context, buffer.data(), bytes) != 1) {
        ok = false;
      }
      if (bytes < buffer.size()) break;
    }
    if (std::ferror(file)) ok = false;
    std::fclose(file);
  }
  if (ok) {
    ok = EVP_DigestFinal_ex(context, digest.data(), &digest_size) == 1 &&
         digest_size == 16;
  }
  EVP_MD_CTX_free(context);
  if (!ok) {
    if (error != nullptr) *error = "cannot checksum " + path.string();
    return {};
  }
  static constexpr char kHex[] = "0123456789abcdef";
  std::string result;
  result.reserve(32);
  for (unsigned int index = 0; index < 16; ++index) {
    result.push_back(kHex[digest[index] >> 4]);
    result.push_back(kHex[digest[index] & 0x0f]);
  }
  return result;
}

bool DownloadPackage(const std::string& url, const std::filesystem::path& path,
                     const std::string& expected_md5, std::uint64_t expected_size,
                     const CancelToken& cancel,
                     const ProgressCallback& progress, std::string* error) {
  if (!TrustedUrl(url, error)) return false;

  CurlHandle curl;
  if (!curl) {
    if (error != nullptr) *error = "cannot initialise HTTP";
    return false;
  }
  CurlSlist headers;
  const std::filesystem::path partial = path.string() + ".part";
  std::uint64_t have = 0;
  std::error_code filesystem_error;
  if (std::filesystem::exists(partial, filesystem_error) && !filesystem_error) {
    const std::uintmax_t existing =
        std::filesystem::file_size(partial, filesystem_error);
    if (!filesystem_error && existing < expected_size) have = existing;
  }
  if (have > 0) {
    const std::string range = "Range: bytes=" + std::to_string(have) + "-";
    headers.list = curl_slist_append(headers.list, range.c_str());
    curl_easy_setopt(curl.handle, CURLOPT_HTTPHEADER, headers.list);
  }

  FileWriter writer;
  writer.file = std::fopen(partial.c_str(), have > 0 ? "ab" : "wb");
  if (writer.file == nullptr) {
    if (error != nullptr) *error = "cannot write " + partial.string();
    return false;
  }

  const std::string user_agent = "RonuxStudio/0.3 (Linux)";
  curl_easy_setopt(curl.handle, CURLOPT_URL, url.c_str());
  curl_easy_setopt(curl.handle, CURLOPT_FOLLOWLOCATION, 1L);
  curl_easy_setopt(curl.handle, CURLOPT_MAXREDIRS, 5L);
  curl_easy_setopt(curl.handle, CURLOPT_PROTOCOLS_STR, "https");
  curl_easy_setopt(curl.handle, CURLOPT_REDIR_PROTOCOLS_STR, "https");
  curl_easy_setopt(curl.handle, CURLOPT_NOSIGNAL, 1L);
  curl_easy_setopt(curl.handle, CURLOPT_CONNECTTIMEOUT_MS, 10000L);
  curl_easy_setopt(curl.handle, CURLOPT_LOW_SPEED_LIMIT, 1024L);
  curl_easy_setopt(curl.handle, CURLOPT_LOW_SPEED_TIME, 60L);
  curl_easy_setopt(curl.handle, CURLOPT_USERAGENT, user_agent.c_str());
  curl_easy_setopt(curl.handle, CURLOPT_WRITEFUNCTION, WriteDownload);
  curl_easy_setopt(curl.handle, CURLOPT_WRITEDATA, &writer);
  curl_easy_setopt(curl.handle, CURLOPT_XFERINFOFUNCTION, ReportProgress);
  curl_easy_setopt(curl.handle, CURLOPT_XFERINFODATA, &progress);
  curl_easy_setopt(curl.handle, CURLOPT_NOPROGRESS, 0L);
  if (const char* ca_bundle = std::getenv("RONUX_CA_BUNDLE")) {
    curl_easy_setopt(curl.handle, CURLOPT_CAINFO, ca_bundle);
  }
  std::string proxy_url;
  const auto proxy = runtime::ReadNetworkProxy(runtime::ProcessEnvironment());
  if (proxy.has_value()) {
    proxy_url = runtime::BuildNetworkProxyUrl(*proxy);
    curl_easy_setopt(curl.handle, CURLOPT_PROXY, proxy_url.c_str());
    if (!proxy->username.empty()) {
      curl_easy_setopt(curl.handle, CURLOPT_PROXYUSERNAME,
                       proxy->username.c_str());
      curl_easy_setopt(curl.handle, CURLOPT_PROXYPASSWORD,
                       proxy->password.c_str());
    }
  }

  std::array<char, CURL_ERROR_SIZE> message{};
  curl_easy_setopt(curl.handle, CURLOPT_ERRORBUFFER, message.data());
  const CURLcode result = curl_easy_perform(curl.handle);
  long status = 0;
  curl_easy_getinfo(curl.handle, CURLINFO_RESPONSE_CODE, &status);
  const bool interrupted = cancel.Cancelled() || writer.failed;
  std::fclose(writer.file);

  if (result != CURLE_OK || interrupted || (status != 200 && status != 206)) {
    if (error != nullptr) {
      if (cancel.Cancelled()) {
        *error = "download cancelled";
      } else if (interrupted) {
        *error = "cannot write downloaded package";
      } else if (message[0] != '\0') {
        *error = message.data();
      } else {
        *error = "cannot download " + path.filename().string();
      }
    }
    if (result == CURLE_OK && status == 200 && !interrupted) {
      std::filesystem::remove(partial, filesystem_error);
    }
    return false;
  }
  if (status == 200 && have > 0) {
    // The server ignored Range, so the appended bytes corrupted the part.
    std::filesystem::remove(partial, filesystem_error);
    return DownloadPackage(url, path, expected_md5, expected_size, cancel,
                           progress, error);
  }

  std::uintmax_t size = 0;
  if (std::filesystem::file_size(partial, filesystem_error) != expected_size) {
    size = std::filesystem::file_size(partial, filesystem_error);
    if (error != nullptr) {
      *error = "downloaded package has the wrong size (" +
               std::to_string(size) + " of " +
               std::to_string(expected_size) + " bytes)";
    }
    return false;
  }
  const std::string digest = FileDigest(partial, error);
  if (digest.empty() || digest != expected_md5) {
    std::filesystem::remove(partial, filesystem_error);
    if (error != nullptr && digest.empty()) {
      *error = "cannot checksum the downloaded package";
    } else if (error != nullptr) {
      *error = "downloaded package is damaged (checksum differs)";
    }
    return false;
  }
  std::filesystem::rename(partial, path, filesystem_error);
  if (filesystem_error) {
    if (error != nullptr) {
      *error = "cannot store downloaded package: " + filesystem_error.message();
    }
    return false;
  }
  return true;
}

std::string ProgressMessage(std::string_view package, std::size_t index,
                            std::size_t count) {
  return "Getting " + std::string(package) + " (" + std::to_string(index) +
         "/" + std::to_string(count) + ")";
}

void Publish(const ProgressCallback& progress, double fraction,
             std::string message) {
  if (progress) progress(fraction, std::move(message));
}

}  // namespace

StudioCheckResult CheckStudioRelease(const StudioPaths& paths,
                                     const StudioState& state,
                                     StudioRelease* latest, bool with_size,
                                     std::string* error) {
  if (latest == nullptr) {
    if (error != nullptr) *error = "no release output supplied";
    return StudioCheckResult::kFailed;
  }
  const std::string json = FetchStudioText(kStudioVersionUrl, error);
  if (json.empty() ||
      !ParseStudioVersionJson(json, latest, error)) {
    return StudioCheckResult::kFailed;
  }
  if (with_size) {
    const std::string manifest_url = StudioPackageUrl(
        latest->version, "rbxPkgManifest.txt");
    const std::string manifest = FetchStudioText(manifest_url, error);
    std::vector<StudioPackage> packages;
    if (manifest.empty() || !ParseStudioManifest(manifest, &packages, error)) {
      if (error != nullptr) {
        *error = "Roblox's file list for " + latest->name + " could not be read";
      }
      return StudioCheckResult::kFailed;
    }
    for (const StudioPackage& package : packages) {
      latest->download_bytes += package.packed;
    }
  }
  const std::string current = CurrentStudioVersion(state);
  if (!current.empty() && current == latest->version &&
      IsStudioVersionReady(paths, current)) {
    return StudioCheckResult::kCurrent;
  }
  if (IsStudioVersionRefused(state, latest->version)) {
    return StudioCheckResult::kRefused;
  }
  return StudioCheckResult::kNewer;
}

bool DownloadStudioRelease(const StudioPaths& paths,
                           const StudioRelease& release,
                           const CancelToken& cancel,
                           const ProgressCallback& progress, std::string* error) {
  if (!IsSafeStudioVersion(release.version)) {
    if (error != nullptr) *error = "unusable Studio version";
    return false;
  }
  std::error_code filesystem_error;
  std::filesystem::create_directories(paths.downloads, filesystem_error);

  const std::string manifest_url =
      StudioPackageUrl(release.version, "rbxPkgManifest.txt");
  Publish(progress, -1.0, "Asking Roblox for the current file list...");
  const std::string manifest = FetchStudioText(manifest_url, error);
  if (manifest.empty()) return false;
  std::vector<StudioPackage> packages;
  if (!ParseStudioManifest(manifest, &packages, error)) return false;

  std::uint64_t total = 0;
  for (const StudioPackage& package : packages) {
    std::string folder;
    if (!PackageTargetFolder(package.name, &folder)) {
      if (error != nullptr) {
        *error = "this Studio build has a package Ronux Studio does not know: " +
                 package.name;
      }
      return false;
    }
    total += package.packed;
  }
  if (total == 0) {
    if (error != nullptr) *error = "Roblox's file list is empty";
    return false;
  }

  std::uint64_t completed = 0;
  for (std::size_t index = 0; index < packages.size(); ++index) {
    if (cancel.Cancelled()) {
      if (error != nullptr) *error = "download cancelled";
      return false;
    }
    const StudioPackage& package = packages[index];
    const std::string url = StudioPackageUrl(release.version, package.name);
    if (url.empty()) {
      if (error != nullptr) *error = "unusable package URL";
      return false;
    }
    const std::filesystem::path destination =
        paths.downloads / (release.version + "-" + package.name);
    Publish(progress, static_cast<double>(completed) / static_cast<double>(total),
            ProgressMessage(package.name, index + 1, packages.size()));
    const ProgressCallback package_progress =
        [&progress, &completed, &total, &package](double fraction,
                                                  const std::string& message) {
          if (!progress) return;
          const double base = fraction < 0
                                  ? static_cast<double>(completed) /
                                        static_cast<double>(total)
                                  : (static_cast<double>(completed) +
                                     fraction * static_cast<double>(package.packed)) /
                                        static_cast<double>(total);
          progress(base, message);
        };
    if (!DownloadPackage(url, destination, package.md5, package.packed, cancel,
                         package_progress, error)) {
      return false;
    }
    completed += package.packed;
  }
  Publish(progress, 1.0, "Roblox Studio downloaded");
  return true;
}

bool UnpackStudioRelease(const StudioPaths& paths,
                         const StudioRelease& release,
                         const CancelToken& cancel,
                         const ProgressCallback& progress, std::string* error) {
  const std::string manifest_url =
      StudioPackageUrl(release.version, "rbxPkgManifest.txt");
  const std::string manifest = FetchStudioText(manifest_url, error);
  if (manifest.empty()) return false;
  std::vector<StudioPackage> packages;
  if (!ParseStudioManifest(manifest, &packages, error)) return false;

  const std::filesystem::path target = StudioVersionFolder(paths, release.version);
  if (target.empty()) {
    if (error != nullptr) *error = "unusable Studio version";
    return false;
  }
  std::error_code filesystem_error;
  std::filesystem::create_directories(target, filesystem_error);
  if (filesystem_error) {
    if (error != nullptr) *error = "cannot create Studio version directory";
    return false;
  }

  std::uint64_t total = 0;
  for (const StudioPackage& package : packages) total += package.unpacked;
  std::uint64_t completed = 0;
  for (std::size_t index = 0; index < packages.size(); ++index) {
    if (cancel.Cancelled()) {
      if (error != nullptr) *error = "install cancelled";
      return false;
    }
    const StudioPackage& package = packages[index];
    std::string folder;
    if (!PackageTargetFolder(package.name, &folder)) {
      if (error != nullptr) {
        *error = "this Studio build has a package Ronux Studio does not know: " +
                 package.name;
      }
      return false;
    }
    const std::filesystem::path archive =
        paths.downloads / (release.version + "-" + package.name);
    const std::filesystem::path destination =
        folder.empty() ? target : target / folder;
    std::filesystem::create_directories(destination, filesystem_error);
    Publish(progress, static_cast<double>(completed) / static_cast<double>(total),
            "Installing " + package.name + " (" + std::to_string(index + 1) +
                "/" + std::to_string(packages.size()) + ")");
    std::size_t files = 0;
    if (!ronux::update::ExtractZipPrefix(
            archive, "", destination, kMaximumUnpackedBytes, &files, error)) {
      return false;
    }
    completed += package.unpacked;
  }
  const std::string settings =
      "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
      "<Settings>\n"
      "\t<ContentFolder>content</ContentFolder>\n"
      "\t<BaseUrl>https://www.roblox.com</BaseUrl>\n"
      "</Settings>\n";
  std::ofstream settings_file(target / "AppSettings.xml", std::ios::trunc);
  settings_file << settings;
  settings_file.close();
  if (!settings_file) {
    if (error != nullptr) *error = "cannot write Studio's AppSettings.xml";
    return false;
  }
  std::ofstream ready(target / kReadyMarker, std::ios::trunc);
  ready << release.version << '\n';
  ready.close();
  if (!ready) {
    if (error != nullptr) *error = "cannot mark the Studio install as ready";
    return false;
  }
  Publish(progress, 1.0, "Roblox Studio installed");
  return true;
}

bool InstallStudioRelease(const StudioPaths& paths,
                          const StudioRelease& release,
                          const CancelToken& cancel,
                          const ProgressCallback& progress, std::string* error) {
  if (!DownloadStudioRelease(paths, release, cancel, progress, error)) {
    return false;
  }
  return UnpackStudioRelease(paths, release, cancel, progress, error);
}

}  // namespace ronux::studio7
