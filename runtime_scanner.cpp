//usr/bin/env g++ -std=c++17 -O2 "$0" -o /tmp/aite_check && exec /tmp/aite_check "$@"

#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace fs = std::filesystem;

namespace aite::runtime {

struct RuntimeInfo {
    std::string folder_name;
    std::string engine_name;
    std::string install_hint;
    fs::path found_path;
    bool found = false;
};

// Virtual/system directories to skip so the scan stays fast and avoids permission loops
bool should_skip_dir(const fs::path& p) {
    static const std::unordered_set<std::string> skip_paths = {
        "/proc", "/sys", "/dev", "/run", "/snap"
    };
    return skip_paths.count(p.string()) > 0;
}

std::vector<RuntimeInfo> scan_runtimes() {
    std::vector<RuntimeInfo> runtimes = {
        {".wine",          "Wine (Windows Layer)",        "https://winehq.org or `sudo dnf/apt install wine`"},
        {".darling",       "Darling (macOS Layer)",       "https://darlinghq.org or build from https://github.com"},
        {".android",       "Android Runtime / SDK",       "https://android.com or Waydroid (https://waydro.id)"},
        {".linux_execute", "AITE Native Linux Module",    "https://github.com (or check AITO module manager)"}
    };

    std::unordered_map<std::string, size_t> lookup;
    for (size_t i = 0; i < runtimes.size(); ++i) {
        lookup[runtimes[i].folder_name] = i;
    }

    size_t remaining = runtimes.size();

    // 1. Fast-path check in $HOME first (where .wine, .darling, .android usually live)
    std::vector<fs::path> search_roots;
    if (const char* home = std::getenv("HOME"); home != nullptr) {
        search_roots.emplace_back(home);
    }
    search_roots.emplace_back("/");

    std::unordered_set<std::string> visited_roots;

    for (const auto& root : search_roots) {
        if (remaining == 0 || !fs::exists(root)) continue;

        std::error_code ec;
        fs::recursive_directory_iterator it(
            root,
            fs::directory_options::skip_permission_denied,
            ec
        );

        for (const auto end = fs::recursive_directory_iterator(); it != end && remaining > 0; it.increment(ec)) {
            if (ec) {
                ec.clear();
                continue;
            }

            const fs::path& current = it->path();

            if (it->is_directory(ec)) {
                if (should_skip_dir(current) || visited_roots.count(current.string())) {
                    it.disable_recursion_pending();
                    continue;
                }

                std::string name = current.filename().string();
                auto found_it = lookup.find(name);
                if (found_it != lookup.end() && !runtimes[found_it->second].found) {
                    runtimes[found_it->second].found = true;
                    runtimes[found_it->second].found_path = current;
                    --remaining;

                    // No need to scan inside a matched runtime folder
                    it.disable_recursion_pending();
                }
            }
        }

        visited_roots.insert(root.string());
    }

    return runtimes;
}

} // namespace aite::runtime

int main() {
    std::cout << "[AITE] Scanning system for runtime environments...\n\n";

    auto results = aite::runtime::scan_runtimes();
    bool any_missing = false;

    for (const auto& rt : results) {
        if (rt.found) {
            std::cout << "[OK]      " << rt.folder_name
                      << " (" << rt.engine_name << ") -> "
                      << rt.found_path.string() << '\n';
        } else {
            any_missing = true;
            std::cout << "[MISSING] " << rt.folder_name
                      << " (" << rt.engine_name << ")\n"
                      << "          Get it here: " << rt.install_hint << '\n';
        }
    }

    if (!any_missing) {
        std::cout << "\n[AITE] All runtime modules detected and ready.\n";
    }

    return any_missing ? 1 : 0;
}
extern "C" {

    int aite_detect_file_type(const char* raw_path) {
        if (!raw_path) {
            return static_cast<int>(aite::files::FileCategory::Unknown);
        }
        return static_cast<int>(
            aite::files::detect_file_type(std::filesystem::path(raw_path))
        );
    }

}
