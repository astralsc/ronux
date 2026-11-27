#include <unistd.h>

#include <minizip/zip.h>

#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <string_view>
#include <vector>

#include <gtest/gtest.h>

#include "studio7/studio7_config.h"
#include "studio7/studio7_manifest.h"
#include "studio7/studio7_paths.h"
#include "studio7/studio7_release.h"
#include "studio7/studio7_state.h"
#include "update/zip_archive.h"

namespace ronux::studio7 {
namespace {

class StudioPathsFixture : public ::testing::Test {
 protected:
  void SetUp() override {
    root_ = std::filesystem::temp_directory_path() /
            ("ronux-studio-core-test-" + std::to_string(::getpid()));
    std::error_code error;
    std::filesystem::remove_all(root_, error);

    paths_.base = root_;
    paths_.versions = root_ / "Versions";
    paths_.downloads = root_ / "Downloads";
    paths_.mods = root_ / "Mods";
    paths_.state_file = root_ / "ronux-studio.ini";
    paths_.config_file = root_ / "config.yaml";
    paths_.log_file = root_ / "ronux-studio.log";

    std::string failure;
    ASSERT_TRUE(EnsureStudioDirectories(paths_, &failure)) << failure;
  }

  void TearDown() override {
    std::error_code error;
    std::filesystem::remove_all(root_, error);
  }

  StudioPaths paths_;

 private:
  std::filesystem::path root_;
};

TEST(StudioManifestTest, ParsesRobloxFormat) {
  constexpr char kManifest[] =
      "v0\n"
      "RobloxStudio.zip\n"
      "D41D8CD98F00B204E9800998ECF8427E\n"
      "128\n"
      "256\n"
      "content-sky.zip\n"
      "00000000000000000000000000000000\n"
      "64\n"
      "96\n";
  std::vector<StudioPackage> packages;
  std::string error;
  ASSERT_TRUE(ParseStudioManifest(kManifest, &packages, &error)) << error;
  ASSERT_EQ(packages.size(), 2U);
  EXPECT_EQ(packages[0].name, "RobloxStudio.zip");
  EXPECT_EQ(packages[0].md5, "d41d8cd98f00b204e9800998ecf8427e");
  EXPECT_EQ(packages[0].packed, 128U);
  EXPECT_EQ(packages[0].unpacked, 256U);
  EXPECT_EQ(packages[1].name, "content-sky.zip");
}

TEST(StudioManifestTest, RejectsIncompleteAndInvalidManifests) {
  std::vector<StudioPackage> packages;
  std::string error;
  EXPECT_FALSE(ParseStudioManifest("v1\nRobloxStudio.zip\n", &packages, &error));
  EXPECT_FALSE(ParseStudioManifest("v0\nRobloxStudio.zip\nabc\n1\n2\n",
                                   &packages, &error));
  EXPECT_FALSE(ParseStudioManifest("v0\nbad/package.zip\n"
                                   "00000000000000000000000000000000\n1\n2\n",
                                   &packages, &error));
  EXPECT_TRUE(packages.empty());
}

TEST(StudioManifestTest, MapsKnownPackageFolders) {
  std::string folder;
  EXPECT_TRUE(PackageTargetFolder("content-textures3.zip", &folder));
  EXPECT_EQ(folder, "PlatformContent/pc/textures");
  EXPECT_TRUE(PackageTargetFolder("ROBLOXSTUDIO.ZIP", &folder));
  EXPECT_TRUE(folder.empty());
  EXPECT_FALSE(PackageTargetFolder("unexpected.zip", &folder));
}

TEST(StudioReleaseTest, ParsesVersionResponseAndBuildsPackageUrl) {
  StudioRelease release;
  std::string error;
  ASSERT_TRUE(ParseStudioVersionJson(
      R"({"version":"0.748.0.7481526","clientVersionUpload":"version-8d7a1009c17e4ff8"})",
      &release, &error));
  EXPECT_EQ(release.version, "version-8d7a1009c17e4ff8");
  EXPECT_EQ(release.name, "0.748.0.7481526");
  EXPECT_EQ(StudioPackageUrl(release.version, "RobloxStudio.zip"),
            "https://setup.rbxcdn.com/version-8d7a1009c17e4ff8-RobloxStudio.zip");
  EXPECT_TRUE(IsSafeStudioVersion(release.version));
  EXPECT_TRUE(StudioPackageUrl("version-../etc", "RobloxStudio.zip").empty());
}

TEST(StudioPathsTest, RejectsUnsafeVersionIds) {
  EXPECT_TRUE(IsSafeVersionId("version-8d7a1009c17e4ff8"));
  EXPECT_FALSE(IsSafeVersionId(""));
  EXPECT_FALSE(IsSafeVersionId("."));
  EXPECT_FALSE(IsSafeVersionId(".."));
  EXPECT_FALSE(IsSafeVersionId("version-1/../2"));
  EXPECT_FALSE(IsSafeVersionId("version-1\\evil"));
}

TEST_F(StudioPathsFixture, ConfigRoundTrips) {
  StudioConfig config;
  config.automatic_updates = false;
  config.register_links = true;
  config.wine_binary = "/usr/bin/wine64";
  config.wine_prefix = "/tmp/ronux-studio-prefix";
  config.renderer = "vulkan";
  config.wine_debug = "err+all";
  config.font = "/tmp/font.ttf";

  std::string error;
  ASSERT_TRUE(SaveStudioConfig(paths_, config, &error)) << error;
  const StudioConfig loaded = LoadStudioConfig(paths_, &error);
  EXPECT_EQ(loaded.version, 1);
  EXPECT_FALSE(loaded.automatic_updates);
  EXPECT_TRUE(loaded.register_links);
  EXPECT_EQ(loaded.wine_binary, config.wine_binary);
  EXPECT_EQ(loaded.wine_prefix, config.wine_prefix);
  EXPECT_EQ(loaded.renderer, "vulkan");
  EXPECT_EQ(loaded.wine_debug, "err+all");
  EXPECT_EQ(loaded.font, config.font);
}

TEST_F(StudioPathsFixture, StateRoundTripsAndTracksRefusals) {
  StudioState state;
  state.Set("version", "version-8d7a1009c17e4ff8");
  state.Set("name", "0.748.0.7481526");
  state.Set("proven", "version-8d7a1009c17e4ff8");
  state.Set("refused", "version-deadbeef");
  state.Set("refused_by", kStudio7Version);

  std::string error;
  ASSERT_TRUE(SaveStudioState(paths_.state_file, state, &error)) << error;
  StudioState loaded;
  ASSERT_TRUE(LoadStudioState(paths_.state_file, &loaded, &error)) << error;
  EXPECT_EQ(CurrentStudioVersion(loaded), "version-8d7a1009c17e4ff8");
  EXPECT_EQ(CurrentStudioName(loaded), "0.748.0.7481526");
  EXPECT_TRUE(IsStudioVersionProven(loaded, "version-8d7a1009c17e4ff8"));
  EXPECT_TRUE(IsStudioVersionRefused(loaded, "version-deadbeef"));
  EXPECT_FALSE(IsStudioVersionRefused(loaded, "version-8d7a1009c17e4ff8"));
}

TEST_F(StudioPathsFixture, VersionFolderIsReadyOnlyWithMarkerAndExecutable) {
  const std::string version = "version-8d7a1009c17e4ff8";
  const std::filesystem::path folder = StudioVersionFolder(paths_, version);
  ASSERT_FALSE(folder.empty());
  EXPECT_FALSE(IsStudioVersionReady(paths_, version));

  std::error_code error;
  std::filesystem::create_directories(folder, error);
  ASSERT_FALSE(error);
  std::ofstream(folder / kReadyMarker) << "ok\n";
  EXPECT_FALSE(IsStudioVersionReady(paths_, version));
  std::ofstream(folder / kStudioExecutable) << "stub\n";
  EXPECT_TRUE(IsStudioVersionReady(paths_, version));
}

TEST_F(StudioPathsFixture, ExtractsRobloxStyleArchiveWithRootEntry) {
  const std::filesystem::path archive =
      paths_.downloads / "roblox-style.zip";
  zipFile zip = zipOpen64(archive.c_str(), APPEND_STATUS_CREATE);
  ASSERT_NE(zip, nullptr);
  const auto add_entry = [&](const char* name, std::string_view contents) {
    EXPECT_EQ(zipOpenNewFileInZip64(zip, name, nullptr, nullptr, 0, nullptr, 0,
                                    nullptr, Z_DEFLATED, Z_DEFAULT_COMPRESSION,
                                    1),
              ZIP_OK);
    EXPECT_EQ(zipWriteInFileInZip(zip, contents.data(), contents.size()),
              ZIP_OK);
    EXPECT_EQ(zipCloseFileInZip(zip), ZIP_OK);
  };
  add_entry("\\", "");
  add_entry("\\Optimized_Embedded_Signature\\", "");
  add_entry("\\Optimized_Embedded_Signature\\signature.bin", "signature");
  add_entry("RobloxStudioBeta.exe", "stub");
  ASSERT_EQ(zipClose(zip, nullptr), ZIP_OK);

  const std::filesystem::path output = paths_.versions / "extracted";
  std::size_t files = 0;
  std::string error;
  ASSERT_TRUE(ronux::update::ExtractZipPrefix(archive, "", output, 1024, &files,
                                              &error))
      << error;
  EXPECT_EQ(files, 2U);
  std::ifstream executable(output / "RobloxStudioBeta.exe");
  const std::string contents((std::istreambuf_iterator<char>(executable)),
                             std::istreambuf_iterator<char>());
  EXPECT_EQ(contents, "stub");
  std::ifstream signature(
      output / "Optimized_Embedded_Signature" / "signature.bin");
  const std::string signature_contents(
      (std::istreambuf_iterator<char>(signature)),
      std::istreambuf_iterator<char>());
  EXPECT_EQ(signature_contents, "signature");
}

}  // namespace
}  // namespace ronux::studio7
