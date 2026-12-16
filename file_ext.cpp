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

    // 2. Scan environment libraries & write registry (lib_manager.rs)
    const char* config_file = "aite-libraries.conf";
    if (aite_scan_and_write_libs(config_file) == 0) {
        std::cout << "[AITE] Library registry updated (" << config_file << ")\n";
    } else {
        std::cerr << "[WARN] Could not write library registry.\n";
    }

    // 3. Hand off to executor (checks runtimes, prints Wine version, and launches)
    return aite::exec::launch_target(target_path);
}
