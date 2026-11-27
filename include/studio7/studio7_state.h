#ifndef RONUX_STUDIO7_STATE_H_
#define RONUX_STUDIO7_STATE_H_

#include <filesystem>
#include <map>
#include <string>
#include <string_view>

namespace ronux::studio7 {

// Small persistent key/value file. Only Ronux Studio writes to it; a lock file
// keeps the background updater and a visible launcher from racing.
class StudioState {
 public:
  std::string Get(std::string_view key) const;
  void Set(std::string key, std::string value);
  bool empty() const { return values_.empty(); }

 private:
  std::map<std::string, std::string> values_;

  friend bool LoadStudioState(const std::filesystem::path&, StudioState*,
                              std::string*);
  friend bool SaveStudioState(const std::filesystem::path&, const StudioState&,
                              std::string*);
};

bool LoadStudioState(const std::filesystem::path& path, StudioState* state,
                     std::string* error = nullptr);

bool SaveStudioState(const std::filesystem::path& path,
                     const StudioState& state, std::string* error = nullptr);

std::string CurrentStudioVersion(const StudioState& state);
std::string CurrentStudioName(const StudioState& state);
bool IsStudioVersionProven(const StudioState& state,
                           std::string_view version);
bool IsStudioVersionRefused(const StudioState& state,
                            std::string_view version);

}  // namespace ronux::studio7

#endif  // RONUX_STUDIO7_STATE_H_
