#include "studio7/studio7_app.h"

#include <chrono>
#include <filesystem>
#include <string>
#include <thread>
#include <utility>

#include "runtime/environment.h"
#include "runtime/failure_dialog.h"
#include "studio7/studio7_links.h"
#include "studio7/studio7_mods.h"
#include "studio7/studio7_payload.h"
#include "studio7/studio7_paths.h"
#include "studio7/studio7_wine.h"

namespace ronux::studio7 {
namespace {

constexpr auto kTrustDelay = std::chrono::seconds(20);

void LogProgress(const StudioPaths& paths, std::string* previous,
                 double fraction, const std::string& message) {
  (void)fraction;
  if (previous == nullptr || *previous != message) {
    WriteLogLine(paths, message);
    if (previous != nullptr) *previous = message;
  }
}

bool RollbackVersion(const StudioPaths& paths, std::string_view failed,
                     std::string* error) {
  StudioState state;
  if (!LoadStudioState(paths.state_file, &state, error)) return false;
  if (state.Get("version") != failed) return true;
  const std::string previous = state.Get("previous");
  if (previous.empty() || previous == failed ||
      !IsStudioVersionReady(paths, previous)) {
    if (error != nullptr) {
      *error = "there is no earlier Studio version to fall back to";
    }
    return false;
  }
  WriteLogLine(paths, "going back to Studio " + state.Get("previous_name") +
                          " (" + previous + ")");
  state.Set("refused", std::string(failed));
  state.Set("refused_by", kStudio7Version);
  state.Set("version", previous);
  state.Set("name", state.Get("previous_name"));
  state.Set("previous", "");
  state.Set("previous_name", "");
  state.Set("proven", "");
  if (!SaveStudioState(paths.state_file, state, error)) return false;
  return ApplyStudioMods(paths, LoadStudioConfig(paths), previous, nullptr);
}

void WatchStudio(const StudioPaths paths, const StudioConfig config,
                 const std::string version, const pid_t process_id) {
  (void)config;
  const auto started = std::chrono::steady_clock::now();
  int status = 0;
  bool exited = false;

  while (std::chrono::steady_clock::now() - started < kTrustDelay) {
    if (PollStudioProcess(process_id, &status)) {
      exited = true;
      break;
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(250));
  }

  StudioState state;
  const bool loaded = LoadStudioState(paths.state_file, &state);
  const bool already_proven =
      loaded && IsStudioVersionProven(state, version);
  if (exited && !already_proven) {
    std::string error;
    const bool recovered = RollbackVersion(paths, version, &error);
    WriteLogLine(paths, "Studio stopped right after it started (" +
                            std::to_string(status) + "): " + error);
    (void)runtime::ShowFailureDialog(
        runtime::ProcessEnvironment(),
        recovered ? "Roblox Studio stopped right after starting. Ronux Studio went "
                    "back to the version that worked before."
                  : "Roblox Studio stopped right after starting. " + error);
    return;
  }

  if (!exited && loaded && state.Get("version") == version) {
    state.Set("proven", version);
    SaveStudioState(paths.state_file, state);
    WriteLogLine(paths, "Studio " + version + " runs on this system");
  }
  (void)WaitForStudioProcess(process_id, &status);
  WriteLogLine(paths, "Studio " + version + " exited with status " +
                          std::to_string(status));
}

}  // namespace

StudioApp::StudioApp(StudioPaths paths) : paths_(std::move(paths)) {}

bool StudioApp::Reload(std::string* error) {
  std::lock_guard<std::mutex> lock(mutex_);
  if (!EnsureStudioDirectories(paths_, error)) return false;
  config_ = LoadStudioConfig(paths_, error);
  if (!LoadStudioState(paths_.state_file, &state_, error)) return false;
  if (state_.empty()) {
    state_.Set("version", "");
    state_.Set("name", "");
    state_.Set("previous", "");
    state_.Set("previous_name", "");
    state_.Set("proven", "");
    state_.Set("refused", "");
    state_.Set("refused_by", "");
    state_.Set("links.register", "false");
    if (!SaveStudioState(paths_.state_file, state_, error)) return false;
  }
  return true;
}

bool StudioApp::SaveConfig(std::string* error) {
  std::lock_guard<std::mutex> lock(mutex_);
  if (!SaveStudioConfig(paths_, config_, error)) return false;
  const bool wanted = config_.register_links;
  if (StudioSchemeLinksEnabled(state_) != wanted) {
    if (!SetStudioSchemeLinks(paths_, &state_, wanted, error)) return false;
  }
  return SaveStudioState(paths_.state_file, state_, error);
}

StudioCheckResult StudioApp::CheckLatest(StudioRelease* release, bool with_size,
                                         std::string* error) {
  std::lock_guard<std::mutex> lock(mutex_);
  return CheckStudioRelease(paths_, state_, release, with_size, error);
}

bool StudioApp::InstallLatest(const CancelToken& cancel,
                              const ProgressCallback& progress,
                              std::string* error) {
  std::lock_guard<std::mutex> lock(mutex_);
  StudioRelease release;
  const StudioCheckResult check = CheckStudioRelease(
      paths_, state_, &release, false, error);
  if (check == StudioCheckResult::kFailed) return false;
  if (check == StudioCheckResult::kCurrent) return true;
  if (check == StudioCheckResult::kRefused) {
    if (error != nullptr) {
      *error = "Roblox Studio " + release.name +
               " does not work with this Ronux Studio version";
    }
    return false;
  }

  WriteLogLine(paths_, "getting Studio " + release.name + " (" +
                           release.version + ")");
  std::string previous_message;
  const ProgressCallback report =
      progress ? progress
               : [&](double fraction, const std::string& message) {
                   LogProgress(paths_, &previous_message, fraction, message);
                 };
  std::error_code filesystem_error;
  const std::filesystem::path target =
      StudioVersionFolder(paths_, release.version);
  if (!InstallStudioRelease(paths_, release, cancel, report, error)) {
    if (!target.empty()) {
      std::filesystem::remove_all(target, filesystem_error);
    }
    return false;
  }

  SwitchTo(release);
  WriteLogLine(paths_, "Studio " + release.name + " (" + release.version +
                           ") is ready");
  RemoveOldVersions();
  std::string mods_error;
  if (!ApplyStudioMods(paths_, config_, release.version, &mods_error)) {
    WriteLogLine(paths_, "mods: " + mods_error);
  }
  return true;
}

bool StudioApp::Open(std::string_view arguments, std::string* error) {
  std::string version;
  {
    std::lock_guard<std::mutex> lock(mutex_);
    version = CurrentStudioVersion(state_);
  }
  if (!IsStudioVersionReady(paths_, version)) {
    if (!InstallLatest(CancelToken{}, {}, error)) return false;
    std::lock_guard<std::mutex> lock(mutex_);
    version = CurrentStudioVersion(state_);
    if (!IsStudioVersionReady(paths_, version)) {
      if (error != nullptr) *error = "Roblox Studio is not installed";
      return false;
    }
  }

  std::lock_guard<std::mutex> lock(mutex_);
  std::string previous_message;
  LogProgress(paths_, &previous_message, -1.0, "Preparing Wine...");
  WineLaunchPlan plan;
  if (!DiscoverWine(paths_, config_, runtime::ProcessEnvironment(), &plan,
                    error)) {
    return false;
  }
  if (!PrepareWinePrefix(plan, error)) return false;
  if (!ApplyStudioMods(paths_, config_, version, error)) return false;

  pid_t process_id = -1;
  if (!StartStudio(plan, StudioVersionFolder(paths_, version), paths_.log_file,
                   arguments, &process_id, error)) {
    return false;
  }
  WriteLogLine(paths_, "started Studio " + version + " (pid " +
                           std::to_string(process_id) + ")");
  std::thread(WatchStudio, paths_, config_, version, process_id).detach();
  return true;
}

bool StudioApp::Remove(std::string* error) {
  std::lock_guard<std::mutex> lock(mutex_);
  std::error_code filesystem_error;
  for (const auto& directory : {paths_.versions, paths_.downloads}) {
    std::filesystem::remove_all(directory, filesystem_error);
  }
  const std::filesystem::path prefix = paths_.base / "wineprefix";
  if (config_.wine_prefix == "auto" || config_.wine_prefix.empty()) {
    std::filesystem::remove_all(prefix, filesystem_error);
  }
  for (const auto& file : {paths_.state_file, paths_.log_file,
                           paths_.base / "ronux-studio.old.log",
                           paths_.base / "window.png"}) {
    std::filesystem::remove(file, filesystem_error);
  }
  state_ = StudioState{};
  WriteLogLine(paths_, "Ronux Studio files removed");
  return true;
}

bool StudioApp::ApplyMods(std::string* error) {
  std::lock_guard<std::mutex> lock(mutex_);
  const std::string version = CurrentStudioVersion(state_);
  if (!IsStudioVersionReady(paths_, version)) {
    if (error != nullptr) *error = "Roblox Studio is not installed";
    return false;
  }
  return ApplyStudioMods(paths_, config_, version, error);
}

bool StudioApp::RefreshLinks(std::string* error) {
  std::lock_guard<std::mutex> lock(mutex_);
  if (!SetStudioSchemeLinks(paths_, &state_, config_.register_links, error)) {
    return false;
  }
  return SaveStudioState(paths_.state_file, state_, error);
}

std::string StudioApp::DescribeStatus() const {
  std::lock_guard<std::mutex> lock(mutex_);
  const std::string version = CurrentStudioVersion(state_);
  if (!IsStudioVersionReady(paths_, version)) {
    return "Roblox Studio is not installed.";
  }
  std::string status =
      "Roblox Studio " + CurrentStudioName(state_) + " (" + version + ")";
  if (IsStudioVersionProven(state_, version)) status += ", tested on this system";
  return status + ".";
}

void StudioApp::SwitchTo(const StudioRelease& release) {
  const std::string current = CurrentStudioVersion(state_);
  if (current == release.version) return;
  if (IsStudioVersionProven(state_, current) &&
      IsStudioVersionReady(paths_, current)) {
    state_.Set("previous", current);
    state_.Set("previous_name", CurrentStudioName(state_));
  }
  state_.Set("version", release.version);
  state_.Set("name", release.name);
  state_.Set("refused", "");
  state_.Set("refused_by", "");
  (void)SaveStudioState(paths_.state_file, state_);
}

bool StudioApp::FallBack(std::string_view failed_version, std::string* error) {
  return RollbackVersion(paths_, failed_version, error);
}

void StudioApp::RemoveOldVersions() {
  const std::string current = CurrentStudioVersion(state_);
  const std::string previous = state_.Get("previous");
  std::error_code filesystem_error;
  for (const auto& entry :
       std::filesystem::directory_iterator(paths_.versions, filesystem_error)) {
    if (filesystem_error) break;
    const std::string name = entry.path().filename().string();
    if (name.rfind("version-", 0) != 0 || name == current || name == previous) {
      continue;
    }
    std::filesystem::remove_all(entry.path(), filesystem_error);
  }
}

}  // namespace ronux::studio7
