# AITE — AITEngine

**AITE (AITEngine)** is an early-stage, open-source project building toward a reusable, cross-platform compatibility engine.

Its long-term ambition is a **universal compatibility layer**: a common foundation for identifying software, discovering runtimes and libraries, and eventually helping software work across different operating-system environments.

> **Status: Early prototype (v0.5.1).** AITE is not yet a complete, integrated, or production-ready compatibility layer. Its components and platform support are still evolving.

## Roadmap

AITE's development is planned around the following platform targets. The order reflects the project's current priorities and the relative complexity of building compatibility and execution support for each environment.

| Platform | Status | Notes |
|---|---|---|
| **Windows** | Current target | The v0.5.1 prototype can run Windows PE executables. |
| **Android** | **In development** | Active development is underway to bring Android execution support into AITE. |
| **macOS** | Planned | A more advanced compatibility target, with significant OS-specific work ahead. |
| **Linux** | Planned | A more advanced compatibility target, with significant OS-specific work ahead. |

The roadmap describes development direction, not a promise that every application or executable format will work. Compatibility will depend on the target OS, runtime, libraries, and application requirements.

## AITE and AITO

The project has two related names:

- **AITE — AITEngine:** the underlying engine. It is intended to be reusable independently by other applications and developers.
- **AITO:** the planned user-facing application, which may provide a graphical interface and a command-line interface built on top of AITE.

This repository is for **AITE**, the engine.

## Current goals

AITE is being developed toward the following capabilities:

- Identify file types and executable formats.
- Discover compatibility runtimes and relevant environment components.
- Find installed libraries and record them in a machine-readable configuration.
- Provide a consistent API that other software can use.
- Eventually support launching or adapting software across different environments.

These are development goals, not a claim that every format, runtime, or platform is already supported.

## Repository contents

The current repository is intentionally small and its structure may change as the engine develops.

| File | Current role |
|---|---|
| `aite.hpp` | Shared declarations, file categories, runtime information, and engine-facing interfaces. |
| `file_ext.cpp` | File identification using file signatures (where implemented) and extension-based fallback. |
| `runtime_scanner.cpp` | Searches for known runtime/environment markers and collects discovery results. |
| `executor.cpp` | Prototype execution/launch logic for selected file categories and available compatibility tools. |
| `lib_manager.rs` | Rust library-discovery and configuration component; scans selected locations and writes `aite-libraries.conf`. |
| `README.md` | Project documentation. |
| `LICENSE` | MIT license. |
| `.gitignore` | Ignores generated files and common build/editor artifacts. |

### Component overview

**File identification**

The C++ file detector combines format/signature checks with extension-based classification. This helps avoid relying on a filename extension alone, although detection coverage is still limited and will need more tests.

**Runtime discovery**

The runtime scanner currently looks for marker directories associated with environments such as Wine, Darling, Android, and an AITE-specific Linux marker. Discovery is only an indication that a marker was found; it does not prove that a runtime is correctly installed or usable.

**Library discovery**

The Rust module searches selected environment and system locations for library files, classifies common library extensions, and writes a tab-delimited `aite-libraries.conf` file. Its search coverage, configuration format, and integration with the C++ engine are still evolving.

**Execution prototype**

The executor contains initial launch paths for selected categories, using locally available tools where applicable. As of **v0.5.1**, AITE can run Windows PE executables. Actual launch success and compatibility depend on the host operating system, installed runtimes, file format, and configuration. This prototype should not be treated as a secure sandbox.

## Technology

- **C++** — core interfaces, file identification, runtime discovery, and execution prototype.
- **Rust** — library discovery and configuration work.

The language boundary and integration approach are still being refined. The shared header currently exposes engine declarations and C-compatible entry points intended to help connect components across the language boundary.

## Development status

AITE is under active development. The current priority is to turn the separate prototype components into a reproducible, tested engine.

Important work still ahead includes:

- Establishing a documented build system and dependency setup.
- Integrating the C++ and Rust components into one build.
- Defining stable public APIs and configuration formats.
- Improving runtime and library discovery accuracy and performance.
- Replacing fragile process-launching approaches with safer argument-based process APIs.
- Adding automated tests and platform-specific validation.
- Clearly documenting supported platforms, formats, and runtime requirements.

## Building and usage

**A complete, verified build procedure is not available yet.** The repository does not currently provide a finalized build configuration and dependency setup, so build commands may change as integration work progresses.

Usage documentation and examples will be added once the engine's build and public interfaces are stable enough to demonstrate reliably.

## Contributing

Contributions, testing, bug reports, and design discussions are welcome.

When proposing or documenting a feature, please distinguish clearly between:

- **Implemented** — present in the repository.
- **Experimental** — present, but incomplete or not reliably validated.
- **Planned** — a future goal that is not implemented yet.

Please discuss substantial architectural changes before building on top of an interface that may still change.

## License

AITE is licensed under the **MIT License**. See [`LICENSE`](LICENSE) for the full license text.

**One engine. Many software environments.**
