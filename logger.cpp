#include "logger.hpp"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <mutex>
#include <string>
#include <vector>

namespace aite::logging {
namespace {
bool minimal_mode = false;
std::mutex log_mutex;

bool important_backend_line(const std::string& line) {
    std::string upper = line;
    std::transform(upper.begin(), upper.end(), upper.begin(),
                   [](unsigned char c) { return static_cast<char>(std::toupper(c)); });

    return upper.find("ERROR") != std::string::npos ||
           upper.find("WARNING") != std::string::npos ||
           upper.find("WARN:") != std::string::npos ||
           upper.find("FAILED") != std::string::npos ||
           upper.find("FAILURE") != std::string::npos ||
           upper.find("FATAL") != std::string::npos ||
           upper.find("CRITICAL") != std::string::npos;
}
} // namespace

void set_minimal(bool enabled) {
    minimal_mode = enabled;
}

bool minimal() {
    return minimal_mode;
}

void log_message(const std::string& level, const std::string& message) {
    std::lock_guard<std::mutex> lock(log_mutex);
    std::ostream& output = (level == "ERROR" || level == "FATAL" || level == "WARNING")
                               ? std::cerr : std::cout;
    output << "[AITE][" << level << "] " << message << '\n';
}

std::filesystem::path backend_log_path(const std::string& backend) {
    const char* home = std::getenv("HOME");
    std::filesystem::path base = home && *home
        ? std::filesystem::path(home) / ".local" / "state" / "aite" / "logs"
        : std::filesystem::current_path() / ".aite" / "logs";

    std::error_code ec;
    std::filesystem::create_directories(base, ec);
    return base / (backend + ".log");
}

void record_backend_output(const std::string& backend, const std::string& line) {
    std::lock_guard<std::mutex> lock(log_mutex);
    std::ofstream log(backend_log_path(backend), std::ios::app);
    if (log) log << line << '\n';

    if (!minimal_mode || important_backend_line(line)) {
        std::cout << line << '\n';
    }
}

int show_backend_log(const std::string& backend, std::size_t last_entries) {
    const auto path = backend_log_path(backend);
    std::ifstream input(path);
    if (!input) {
        std::cout << "[AITE] No " << backend << " log exists yet.\n"
                  << "[AITE] Log location: " << path.string() << '\n';
        return 0;
    }

    if (last_entries == 0) {
        std::string line;
        while (std::getline(input, line)) std::cout << line << '\n';
        return 0;
    }

    // Keep only the requested tail entries without loading the entire log.
    std::vector<std::string> tail;
    std::string line;
    while (std::getline(input, line)) {
        if (tail.size() == last_entries) tail.erase(tail.begin());
        tail.push_back(line);
    }
    for (const auto& entry : tail) std::cout << entry << '\n';
    return 0;
}

} // namespace aite::logging
