#ifndef RONUX_UPDATE_STATE_FILE_H_
#define RONUX_UPDATE_STATE_FILE_H_

#include <filesystem>
#include <nlohmann/json.hpp>

namespace ronux::update {

nlohmann::json ReadStateFile(const std::filesystem::path& path);
bool WriteStateFile(const std::filesystem::path& path,
                    const nlohmann::json& document);

}

#endif
