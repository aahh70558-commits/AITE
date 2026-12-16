#include "aite.hpp"

#include <array>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <memory>
#include <string>

namespace aite::exec {

// Helper to run a quick command and capture its stdout (e.g., "wine --version")
std::string get_command_output(const char* cmd) {
    std::array<char, 128> buffer{};
    std::string result;

    std::unique_ptr<FILE, decltype(&pclose)> pipe(popen(cmd, "r"), pclose);
    if (!pipe) {
        return "Unknown version";
    }

    while (fgets(buffer.data(), buffer.size(), pipe.get()) != nullptr) {
        result += buffer.data();
    }

    // Strip trailing newline
    while (!result.empty() && (result.back() == '\n' || result.back() == '\r')) {
        result.pop_back();
    }

    return result.empty() ? "Unknown version" : result;
}

int launch_target(const std::filesystem::path& target_path) {
    auto category = aite::files::detect_file_type(target_path);
    auto runtimes = aite::runtime::scan_runtimes();

    auto find_runtime = [&](const std::string& folder) -> const aite::runtime::RuntimeInfo* {
        for (const auto& rt : runtimes) {
            if (rt.folder_name == folder && rt.found) {
                return &rt;
            }
        }
        return nullptr;
    };

    std::string command;

    switch (category) {
        case aite::files::FileCategory::WindowsExecutable: {
            const auto* wine_rt = find_runtime(".wine");
            if (!wine_rt) {
                std::cerr << "[AITE] Wine is required to run Windows executables.\n"
                          << "       Install hint: https://winehq.org or `sudo dnf/apt install wine`\n";
                return 1;
            }

            // Print Wine version before launching
            std::string wine_ver = get_command_output("wine --version 2>/dev/null");
            std::cout << "[AITE] Runtime Version: " << wine_ver << "\n";

            command = "wine \"" + target_path.string() + "\"";
            break;
        }

        case aite::files::FileCategory::MacApplication: {
            const auto* darling_rt = find_runtime(".darling");
            if (!darling_rt) {
                std::cerr << "[AITE] Darling is required to run macOS applications.\n"
                          << "       Install hint: https://darlinghq.org";
                return 1;
            }
            command = "darling shell \"" + target_path.string() + "\"";
            break;
        }

        case aite::files::FileCategory::AndroidPackage: {
            const auto* android_rt = find_runtime(".android");
            if (!android_rt) {
                std::cerr << "[AITE] Android runtime/Waydroid is required to run APK packages.\n"
                          << "       Install hint: https://waydro.id";
                return 1;
            }
            command = "waydroid app install \"" + target_path.string() + "\"";
            break;
        }

        case aite::files::FileCategory::LinuxExecutable: {
            command = "\"" + target_path.string() + "\"";
            break;
        }

        default:
            std::cerr << "[AITE] Cannot execute file type: "
                      << aite::files::category_to_string(category) << "\n";
            return 1;
    }

    std::cout << "[AITE] Launching: " << command << "\n\n";
    return std::system(command.c_str());
}

} // namespace aite::exec
