#include "studio7/studio7_state.h"

#include "studio7/studio7_paths.h"

#include <fcntl.h>
#include <sys/file.h>
#include <unistd.h>

#include <algorithm>
#include <cerrno>
#include <cstring>
#include <fstream>
#include <utility>

namespace ronux::studio7 {
namespace {

class StateLock final {
 public:
  explicit StateLock(const std::filesystem::path& path, bool exclusive) {
    const std::filesystem::path lock_path = path.string() + ".lock";
    descriptor_ = open(lock_path.c_str(),
                       O_RDWR | O_CREAT | O_CLOEXEC | O_NOFOLLOW, 0600);
    if (descriptor_ < 0) return;
    const int operation = exclusive ? LOCK_EX : LOCK_SH;
    while (flock(descriptor_, operation) != 0 && errno == EINTR) {
    }
    held_ = true;
  }

  ~StateLock() {
    if (!held_) return;
    (void)flock(descriptor_, LOCK_UN);
    close(descriptor_);
  }

  bool held() const { return held_; }

 private:
  int descriptor_ = -1;
  bool held_ = false;
};

std::string Sanitise(std::string_view value) {
  std::string result;
  result.reserve(value.size());
  for (const char character : value) {
    if (character == '\n' || character == '\r' || character == '\0') continue;
    result.push_back(character);
  }
  return result;
}

}  // namespace

std::string StudioState::Get(std::string_view key) const {
  const auto found = values_.find(std::string(key));
  return found == values_.end() ? std::string{} : found->second;
}

void StudioState::Set(std::string key, std::string value) {
  values_[std::move(key)] = Sanitise(value);
}

bool LoadStudioState(const std::filesystem::path& path, StudioState* state,
                     std::string* error) {
  if (state == nullptr) {
    if (error != nullptr) *error = "no state object supplied";
    return false;
  }
  StateLock lock(path, false);
  if (!lock.held()) {
    if (error != nullptr) *error = "cannot lock Ronux Studio state";
    return false;
  }
  std::map<std::string, std::string> values;
  std::ifstream input(path);
  std::string line;
  while (std::getline(input, line)) {
    if (!line.empty() && line.back() == '\r') line.pop_back();
    if (line.empty() || line.front() == '#' || line.front() == '[') continue;
    const std::size_t separator = line.find('=');
    if (separator == std::string::npos || separator == 0) continue;
    values[line.substr(0, separator)] = line.substr(separator + 1);
  }
  state->values_ = std::move(values);
  return true;
}

bool SaveStudioState(const std::filesystem::path& path,
                     const StudioState& state, std::string* error) {
  StateLock lock(path, true);
  if (!lock.held()) {
    if (error != nullptr) *error = "cannot lock Ronux Studio state";
    return false;
  }
  const std::filesystem::path temporary = path.string() + ".tmp";
  std::ofstream output(temporary, std::ios::trunc);
  if (!output.is_open()) {
    if (error != nullptr) *error = "cannot write Ronux Studio state";
    return false;
  }
  output << "[studio]\n";
  for (const auto& entry : state.values_) {
    if (entry.first.empty()) continue;
    output << entry.first << '=' << entry.second << '\n';
  }
  output.close();
  if (!output) {
    if (error != nullptr) *error = "cannot flush Ronux Studio state";
    return false;
  }
  std::error_code filesystem_error;
  std::filesystem::rename(temporary, path, filesystem_error);
  if (filesystem_error) {
    if (error != nullptr) {
      *error = "cannot replace Ronux Studio state: " + filesystem_error.message();
    }
    return false;
  }
  return true;
}

std::string CurrentStudioVersion(const StudioState& state) {
  return state.Get("version");
}

std::string CurrentStudioName(const StudioState& state) {
  const std::string name = state.Get("name");
  return name.empty() ? std::string("(unnamed)") : name;
}

bool IsStudioVersionProven(const StudioState& state,
                           std::string_view version) {
  return !version.empty() && state.Get("proven") == version;
}

bool IsStudioVersionRefused(const StudioState& state,
                            std::string_view version) {
  return !version.empty() && state.Get("refused") == version &&
         state.Get("refused_by") == kStudio7Version;
}

}  // namespace ronux::studio7
