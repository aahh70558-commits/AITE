#pragma once

#include <cstddef>
#include <filesystem>
#include <string>

namespace aite::logging {

void set_minimal(bool enabled);
bool minimal();
void log_message(const std::string& level, const std::string& message);
void record_backend_output(const std::string& backend, const std::string& line);
int show_backend_log(const std::string& backend, std::size_t last_entries = 0);
std::filesystem::path backend_log_path(const std::string& backend);

} // namespace aite::logging
