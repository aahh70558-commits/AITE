#include <algorithm>
#include <array>
#include <cctype>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>

namespace aite::files {

    enum class FileCategory {
        WindowsExecutable,
        AndroidPackage,
        LinuxExecutable,
        MacApplication,
        MacDiskImage,
        Document,
        Data,
        Programming,
        Web,
        Unknown,
        Folder
    };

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

        // Mach-O 32/64-bit (BE & LE) + Universal Fat Binary (0xCAFEBABE)
        // Note: 0xCAFEBABE is shared with Java .class files; checking nfat_arch < 20 avoids false positives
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

    // Android APK: ZIP magic bytes ('P' 'K' 0x03 0x04) + "AndroidManifest.xml" in local headers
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

    FileCategory detect_file_type(
        const std::filesystem::path& path
    ) {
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

        // Fallback to extension checks for scripts, text formats, disk images, or unreadable files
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

}
