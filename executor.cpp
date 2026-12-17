#include "aite.hpp"
#include "logger.hpp"

#include <array>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

namespace aite::exec {
namespace {

std::string get_command_output(const char* cmd) {
    std::array<char, 128> buffer{};
    std::string result;
    std::unique_ptr<FILE, decltype(&pclose)> pipe(popen(cmd, "r"), pclose);
    if (!pipe) return "Unknown version";

    while (fgets(buffer.data(), static_cast<int>(buffer.size()), pipe.get()) != nullptr) {
        result += buffer.data();
    }
    while (!result.empty() && (result.back() == '\n' || result.back() == '\r')) {
        result.pop_back();
    }
    return result.empty() ? "Unknown version" : result;
}

// Execute an argument vector directly (no shell interpolation), capture combined
// stdout/stderr, and save all backend output even when --min hides routine lines.
int run_backend(const std::string& backend, const std::vector<std::string>& args) {
    if (args.empty()) return 1;

    int output_pipe[2];
    if (pipe(output_pipe) != 0) {
        aite::logging::log_message("ERROR", "Could not create backend output pipe.");
        return 1;
    }

    const pid_t child = fork();
    if (child < 0) {
        close(output_pipe[0]);
        close(output_pipe[1]);
        aite::logging::log_message("ERROR", "Could not start backend process.");
        return 1;
    }

    if (child == 0) {
        close(output_pipe[0]);
        dup2(output_pipe[1], STDOUT_FILENO);
        dup2(output_pipe[1], STDERR_FILENO);
        close(output_pipe[1]);

        std::vector<char*> argv;
        argv.reserve(args.size() + 1);
        for (const auto& arg : args) argv.push_back(const_cast<char*>(arg.c_str()));
        argv.push_back(nullptr);
        execvp(argv[0], argv.data());
        _exit(errno == ENOENT ? 127 : 126);
    }

    close(output_pipe[1]);
    std::string line;
    char buffer[4096];
    ssize_t bytes = 0;
    while ((bytes = read(output_pipe[0], buffer, sizeof(buffer))) > 0) {
        for (ssize_t i = 0; i < bytes; ++i) {
            if (buffer[i] == '\n') {
                aite::logging::record_backend_output(backend, line);
                line.clear();
            } else {
                line.push_back(buffer[i]);
            }
        }
    }
    if (!line.empty()) aite::logging::record_backend_output(backend, line);
    close(output_pipe[0]);

    int status = 0;
    pid_t waited;
    do {
        waited = waitpid(child, &status, 0);
    } while (waited < 0 && errno == EINTR);
    if (waited < 0) {
        aite::logging::log_message("ERROR", "Could not collect backend process status.");
        return 1;
    }
    if (WIFEXITED(status)) return WEXITSTATUS(status);
    if (WIFSIGNALED(status)) return 128 + WTERMSIG(status);
    return 1;
}

} // namespace

int launch_target(const std::filesystem::path& target_path) {
    const auto category = aite::files::detect_file_type(target_path);
    const auto runtimes = aite::runtime::scan_runtimes();

    auto find_runtime = [&](const std::string& folder) -> const aite::runtime::RuntimeInfo* {
        for (const auto& rt : runtimes) {
            if (rt.folder_name == folder && rt.found) return &rt;
        }
        return nullptr;
    };

    std::vector<std::string> command;
    std::string backend;

    switch (category) {
        case aite::files::FileCategory::WindowsExecutable: {
            if (!find_runtime(".wine")) {
                aite::logging::log_message("ERROR", "Wine is required to run Windows executables.");
                aite::logging::log_message("INFO", "Install hint: https://winehq.org");
                return 1;
            }
            const std::string wine_version = get_command_output("wine --version 2>/dev/null");
            aite::logging::log_message("INFO", "Runtime Version: " + wine_version);
            backend = "wine";
            command = {"wine", target_path.string()};
            break;
        }

        case aite::files::FileCategory::MacApplication:
            if (!find_runtime(".darling")) {
                aite::logging::log_message("ERROR", "Darling is required to run macOS applications.");
                aite::logging::log_message("INFO", "Install hint: https://darlinghq.org");
                return 1;
            }
            backend = "darling";
            command = {"darling", "shell", target_path.string()};
            break;

        case aite::files::FileCategory::AndroidPackage:
            if (!find_runtime(".android")) {
                aite::logging::log_message("ERROR", "Android runtime/Waydroid is required to run APK packages.");
                aite::logging::log_message("INFO", "Install hint: https://waydro.id");
                return 1;
            }
            backend = "waydroid";
            command = {"waydroid", "app", "install", target_path.string()};
            break;

        case aite::files::FileCategory::LinuxExecutable:
            backend = "linux";
            command = {target_path.string()};
            break;

        default:
            aite::logging::log_message("ERROR", "Cannot execute file type: " +
                                       aite::files::category_to_string(category));
            return 1;
    }

    aite::logging::log_message("INFO", "Launching through " + backend + " backend.");
    const int result = run_backend(backend, command);
    if (result != 0) {
        aite::logging::log_message("ERROR", backend + " backend exited with status " +
                                   std::to_string(result) + ".");
    }
    return result;
}

} // namespace aite::exec
