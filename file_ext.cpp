#include "aite.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

namespace aite::files {

std::string get_extension(const std::filesystem::path& path) {
    std::string ext = path.extension().string();

    std::transform(
        ext.begin(),
        ext.end(),
        ext.begin(),
        [](unsigned char c) {
            return static_cast<char>(std::tolower(c));
        }
    );

    return ext;
}

// Linux ELF: 0x7F 'E' 'L' 'F'
bool is_elf(std::ifstream& file) {
    file.clear();
    file.seekg(0, std::ios::beg);

    unsigned char magic[4]{};
    file.read(reinterpret_cast<char*>(magic), 4);

    return file.gcount() == 4 &&
           magic[0] == 0x7F &&
           magic[1] == 'E' &&
           magic[2] == 'L' &&
           magic[3] == 'F';
}

// Windows PE: 'M' 'Z' at 0x00, plus 'P' 'E' '\0' '\0' at e_lfanew offset
bool is_pe(std::ifstream& file) {
    file.clear();
    file.seekg(0, std::ios::beg);

    unsigned char dos_header[64]{};
    file.read(reinterpret_cast<char*>(dos_header), sizeof(dos_header));
    if (file.gcount() < 64 || dos_header[0] != 'M' || dos_header[1] != 'Z') {
        return false;
    }

    uint32_t pe_offset = static_cast<uint32_t>(dos_header[60]) |
                         (static_cast<uint32_t>(dos_header[61]) << 8) |
                         (static_cast<uint32_t>(dos_header[62]) << 16) |
                         (static_cast<uint32_t>(dos_header[63]) << 24);

    file.seekg(pe_offset, std::ios::beg);
    if (!file) return false;

    unsigned char pe_sig[4]{};
    file.read(reinterpret_cast<char*>(pe_sig), 4);

    return file.gcount() == 4 &&
           pe_sig[0] == 'P' &&
           pe_sig[1] == 'E' &&
           pe_sig[2] == 0x00 &&
           pe_sig[3] == 0x00;
}

// macOS Mach-O (32-bit, 64-bit, reverse-endian, and Universal Fat binaries)
bool is_macho(std::ifstream& file) {
    file.clear();
    file.seekg(0, std::ios::beg);

    unsigned char magic[4]{};
    file.read(reinterpret_cast<char*>(magic), 4);
    if (file.gcount() < 4) return false;

    uint32_t m = (static_cast<uint32_t>(magic[0]) << 24) |
                 (static_cast<uint32_t>(magic[1]) << 16) |
                 (static_cast<uint32_t>(magic[2]) << 8) |
                 static_cast<uint32_t>(magic[3]);

    if (m == 0xFEEDFACE || m == 0xCEFAEDFE ||
        m == 0xFEEDFACF || m == 0xCFFAEDFE) {
        return true;
    }

    if (m == 0xCAFEBABE || m == 0xBEBAFECA) {
        unsigned char count_bytes[4]{};
        file.read(reinterpret_cast<char*>(count_bytes), 4);
        if (file.gcount() < 4) return false;

        uint32_t nfat_arch = (static_cast<uint32_t>(count_bytes[0]) << 24) |
                             (static_cast<uint32_t>(count_bytes[1]) << 16) |
                             (static_cast<uint32_t>(count_bytes[2]) << 8) |
                             static_cast<uint32_t>(count_bytes[3]);
        return nfat_arch > 0 && nfat_arch < 20;
    }

    return false;
}

// Android APK: ZIP magic bytes ('P' 'K' 0x03 0x04) + "AndroidManifest.xml"
bool is_apk(std::ifstream& file) {
    file.clear();
    file.seekg(0, std::ios::beg);

    unsigned char buf[4096]{};
    file.read(reinterpret_cast<char*>(buf), sizeof(buf));
    std::streamsize bytes_read = file.gcount();

    if (bytes_read < 4 ||
        buf[0] != 'P' || buf[1] != 'K' ||
        buf[2] != 0x03 || buf[3] != 0x04) {
        return false;
    }

    constexpr char target[] = "AndroidManifest.xml";
    constexpr std::size_t target_len = sizeof(target) - 1;

    const auto* begin = buf;
    const auto* end = buf + bytes_read;
    return std::search(begin, end, target, target + target_len) != end;
}

// PDF magic bytes: "%PDF-"
bool is_pdf(std::ifstream& file) {
    file.clear();
    file.seekg(0, std::ios::beg);

    unsigned char magic[5]{};
    file.read(reinterpret_cast<char*>(magic), 5);

    return file.gcount() == 5 &&
           magic[0] == '%' &&
           magic[1] == 'P' &&
           magic[2] == 'D' &&
           magic[3] == 'F' &&
           magic[4] == '-';
}

FileCategory detect_file_type(const std::filesystem::path& path) {
    std::error_code error;
    const std::string ext = get_extension(path);

    if (ext == ".app")
        return FileCategory::MacApplication;

    if (std::filesystem::is_directory(path, error) && !error)
        return FileCategory::Folder;

    if (std::filesystem::is_regular_file(path, error) && !error) {
        std::ifstream file(path, std::ios::binary);
        if (file) {
            if (is_elf(file))
                return FileCategory::LinuxExecutable;

            if (is_pe(file))
                return FileCategory::WindowsExecutable;

            if (is_macho(file))
                return FileCategory::MacApplication;

            if (is_apk(file))
                return FileCategory::AndroidPackage;

            if (is_pdf(file))
                return FileCategory::Document;
        }
    }

    if (ext == ".exe")
        return FileCategory::WindowsExecutable;

    if (ext == ".apk")
        return FileCategory::AndroidPackage;

    if (ext == ".dmg")
        return FileCategory::MacDiskImage;

    if (ext == ".txt" || ext == ".pdf" || ext == ".md" || ext == ".log")
        return FileCategory::Document;

    if (ext == ".json" || ext == ".toml")
        return FileCategory::Data;

    if (ext == ".py" || ext == ".cpp" || ext == ".cs")
        return FileCategory::Programming;

    if (ext == ".css" || ext == ".js" || ext == ".html")
        return FileCategory::Web;

    return FileCategory::Unknown;
}

std::string category_to_string(FileCategory category) {
    switch (category) {
        case FileCategory::WindowsExecutable: return "Windows Executable (PE)";
        case FileCategory::AndroidPackage:    return "Android Package (APK)";
        case FileCategory::LinuxExecutable:   return "Linux Executable (ELF)";
        case FileCategory::MacApplication:    return "macOS Application (Mach-O/.app)";
        case FileCategory::MacDiskImage:      return "macOS Disk Image (DMG)";
        case FileCategory::Document:          return "Document";
        case FileCategory::Data:              return "Data File";
        case FileCategory::Programming:       return "Source Code";
        case FileCategory::Web:               return "Web Asset";
        case FileCategory::Folder:            return "Directory / Folder";
        default:                              return "Unknown File Type";
    }
}

} // namespace aite::files

// C-ABI export for external/Rust callers
extern "C" int aite_detect_file_type(const char* raw_path) {
    if (!raw_path) {
        return static_cast<int>(aite::files::FileCategory::Unknown);
    }
    return static_cast<int>(
        aite::files::detect_file_type(std::filesystem::path(raw_path))
    );
}

// Main CLI Entry Point
int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: " << argv[0] << " <path-to-target-file>\n";
        return 1;
    }

    std::filesystem::path target_path(argv[1]);
    if (!std::filesystem::exists(target_path)) {
        std::cerr << "[ERROR] Target path does not exist: " << target_path << "\n";
        return 1;
    }

    // 1. Identify input file
    auto category = aite::files::detect_file_type(target_path);
    std::cout << "[AITE] Target:   " << target_path.string() << "\n";
    std::cout << "[AITE] Detected: " << aite::files::category_to_string(category) << "\n\n";

    // 2. Scan available compatibility runtimes (from runtime_scanner.cpp)
    std::cout << "[AITE] Scanning system for runtime environments...\n";
    auto runtimes = aite::runtime::scan_runtimes();
    for (const auto& rt : runtimes) {
        if (rt.found) {
            std::cout << "[OK]      " << rt.folder_name
                      << " (" << rt.engine_name << ") -> "
                      << rt.found_path.string() << '\n';
        } else {
            std::cout << "[MISSING] " << rt.folder_name
                      << " (" << rt.engine_name << ")\n"
                      << "          Get it here: " << rt.install_hint << '\n';
        }
    }

    // 3. Scan environment libraries & write registry (from lib_manager.rs)
    std::cout << "\n[AITE] Scanning environment libraries via Rust module...\n";
    const char* config_file = "aite-libraries.conf";
    if (aite_scan_and_write_libs(config_file) == 0) {
        std::cout << "[OK]      Library registry written to " << config_file << "\n";
    } else {
        std::cerr << "[ERROR]   Failed to scan or write library registry.\n";
        return 1;
    }

    return 0;
}
