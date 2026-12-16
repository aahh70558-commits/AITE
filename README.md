# AITO

**AITO** is a work-in-progress compatibility project aiming to make software from different platforms and environments easier to identify, manage, and eventually run through a unified interface.

Its long-term ambition is to become a **universal compatibility layer**.

> **Project status:** Early development. AITO's architecture and capabilities are still being developed. Features described as planned or in progress are not necessarily implemented yet.

## Project overview

AITO is intended to have two main parts:

- **AITO** — the user-facing application, planned to provide a graphical interface for everyday users as well as a command-line interface.
- **AITEngine (AITE)** — the underlying engine, intended to be usable independently by other developers and projects.

The goal is to keep the engine reusable rather than making it inseparable from the AITO interface.

## Goals

- Identify files and executable formats from different operating-system environments.
- Detect relevant compatibility tools and runtime environments.
- Build a foundation for managing compatibility components and libraries.
- Provide a consistent interface for users and developers.
- Work toward broader cross-platform software compatibility.

These are project goals, not a claim that every capability is currently available.

## Technology

AITO/AITE currently use **C++ and Rust**.

The implementation is evolving, so the final division of responsibilities between the languages and the overall module architecture have not yet been finalized.

## Current development

The following components have been part of the development work:

| Component | Purpose |
|---|---|
| `file_ext.cpp` | File identification, including format/signature checks and extension-based fallback. |
| `runtime_scanner.cpp` | Scanning for compatibility runtimes and environment markers. |
| Rust library configuration module (planned) | A proposed module to inspect environment libraries and produce a library list/configuration. Its final design is not yet settled. |

The runtime-scanning work has considered environments and tools such as Wine, Darling, Android, and AITE-specific Linux module markers. Detection does not by itself mean that AITO can run software from those environments yet.

## Planned direction

AITO is being designed toward a larger compatibility system. Potential areas of development include:

- More file-format and executable detection.
- Runtime and dependency discovery.
- Library and environment configuration.
- Execution and compatibility management.
- Translation and adaptation between supported formats or environments.
- A developer-facing engine API.

The exact scope and implementation of these features may change as development progresses.

## Project structure

The source tree is still evolving. A possible organization is:

```text
AITO/
├── README.md
├── LICENSE
├── include/
│   └── aitengine/
├── src/
│   ├── file_ext.cpp
│   ├── runtime_scanner.cpp
│   ├── execution/
│   └── translation/
└── tests/
```

This is an illustrative layout, not a guarantee that every directory or file already exists.

## Building

Build instructions are not included yet because the build system, dependencies, and project structure are still being established.

Once those are finalized, this section should document:

1. Required compilers and toolchains.
2. Required dependencies.
3. Configuration and build commands.
4. How to run AITO and use AITE independently.

## Usage

Usage examples will be added as the command-line interface, graphical interface, and engine API take shape.

## Contributing

AITO and AITEngine are intended to be open to developer contributions. Contribution guidelines, coding conventions, and the development workflow will be documented as the project matures.

Please make it clear in contributions and documentation whether a feature is implemented, experimental, or only proposed.

## License

AITO and AITEngine are licensed under the **MIT License**. See the [`LICENSE`](LICENSE) file for the full license text.

## Project ambition

AITO is an ambitious, long-term project. The immediate work is to build reliable foundations for file identification, runtime discovery, and library configuration, then expand toward the broader goal:

**One compatibility layer. Many software environments.**
