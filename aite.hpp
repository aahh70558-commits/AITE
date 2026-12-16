#pragma once
#include <filesystem>
#include <string>
#include <vector>

namespace aite::files {
enum class FileCategory {
    WindowsExecutable, AndroidPackage, LinuxExecutable,
    MacApplication, MacDiskImage, Document, Data,
    Programming, Web, Unknown, Folder
};
FileCategory detect_file_type(const std::filesystem::path& path);
std::string category_to_string(FileCategory category);
}

namespace aite::runtime {
struct RuntimeInfo {
    std::string folder_name;
    std::string engine_name;
    std::string install_hint;
    std::filesystem::path found_path;
    bool found = false;
};
std::vector<RuntimeInfo> scan_runtimes();
}

namespace aite::exec {
int launch_target(const std::filesystem::path& target_path);
}

extern "C" {
    int aite_detect_file_type(const char* raw_path);
    int aite_scan_and_write_libs(const char* output_path);
}
