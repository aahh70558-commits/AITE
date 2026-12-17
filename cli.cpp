#include "aite.hpp"
#include "logger.hpp"

#include <charconv>
#include <filesystem>
#include <iostream>
#include <string>
#include <string_view>

namespace {
void print_help(const char* program) {
    std::cout
        << "AITE — AITEngine\n"
        << "Usage: " << program << " [options] <target-path>\n\n"
        << "Options:\n"
        << "  --help             Show this help message.\n"
        << "  --min              Hide routine backend output; keep important warnings/errors.\n"
        << "  --wine-error [N]   Show the Wine log. If N is supplied, show the latest N lines.\n\n"
        << "Examples:\n"
        << "  " << program << " game.exe\n"
        << "  " << program << " --min game.exe\n"
        << "  " << program << " --wine-error\n"
        << "  " << program << " --wine-error 7\n";
}

bool parse_count(std::string_view value, std::size_t& result) {
    if (value.empty()) return false;
    std::size_t parsed = 0;
    const auto conversion = std::from_chars(value.data(), value.data() + value.size(), parsed);
    if (conversion.ec != std::errc{} || conversion.ptr != value.data() + value.size()) return false;
    result = parsed;
    return true;
}
} // namespace

int main(int argc, char* argv[]) {
    bool minimal_mode = false;
    bool show_wine_log = false;
    std::size_t wine_log_count = 0;
    std::filesystem::path target_path;

    for (int i = 1; i < argc; ++i) {
        const std::string_view arg(argv[i]);

        if (arg == "--help" || arg == "-h") {
            print_help(argv[0]);
            return 0;
        }
        if (arg == "--min") {
            minimal_mode = true;
            continue;
        }
        if (arg == "--wine-error") {
            show_wine_log = true;
            if (i + 1 < argc && argv[i + 1][0] != '-') {
                std::size_t parsed = 0;
                if (!parse_count(argv[i + 1], parsed)) {
                    std::cerr << "[AITE][ERROR] --wine-error expects a positive line count.\n";
                    return 2;
                }
                wine_log_count = parsed;
                ++i;
            }
            continue;
        }
        if (!arg.empty() && arg.front() == '-') {
            std::cerr << "[AITE][ERROR] Unknown option: " << arg << "\n"
                      << "Run '" << argv[0] << " --help' for usage.\n";
            return 2;
        }
        if (!target_path.empty()) {
            std::cerr << "[AITE][ERROR] Only one target path can be supplied.\n";
            return 2;
        }
        target_path = std::filesystem::path(argv[i]);
    }

    if (show_wine_log) {
        return aite::logging::show_backend_log("wine", wine_log_count);
    }

    if (target_path.empty()) {
        print_help(argv[0]);
        return 2;
    }

    aite::logging::set_minimal(minimal_mode);

    std::error_code ec;
    if (!std::filesystem::exists(target_path, ec) || ec) {
        aite::logging::log_message("ERROR", "Target path does not exist: " + target_path.string());
        return 1;
    }

    const auto category = aite::files::detect_file_type(target_path);
    aite::logging::log_message("INFO", "Target: " + target_path.string());
    aite::logging::log_message("INFO", "Detected: " + aite::files::category_to_string(category));

    const char* config_file = "aite-libraries.conf";
    if (aite_scan_and_write_libs(config_file) == 0) {
        aite::logging::log_message("INFO", std::string("Library registry updated (") + config_file + ")");
    } else {
        aite::logging::log_message("WARNING", "Could not write library registry.");
    }

    return aite::exec::launch_target(target_path);
}
