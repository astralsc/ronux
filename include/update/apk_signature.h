#ifndef RONUX_UPDATE_APK_SIGNATURE_H_
#define RONUX_UPDATE_APK_SIGNATURE_H_

#include <filesystem>
#include <string>
#include <vector>

namespace ronux::update {

struct ApkSignatureResult {
  std::vector<std::string> certificate_sha256;
  std::string error;

  explicit operator bool() const { return error.empty(); }
};

ApkSignatureResult VerifyApkSignature(const std::filesystem::path& apk_path);

}  // namespace ronux::update

#endif  // RONUX_UPDATE_APK_SIGNATURE_H_
