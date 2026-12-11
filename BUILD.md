# Build guide

## Requirements

- CMake 3.20 or newer.
- A C++20 compiler. On Windows, install/configure Visual Studio C++ Build Tools or LLVM/Clang.
- Windows SDK SQLite (`winsqlite3`), included with the selected Windows SDK, or SQLite development headers/library on Linux.
- Git and network access for CMake's first-time download of pinned llama.cpp source. The source can also be placed at `third_party/llama.cpp`.
- A GGUF model file for natural-language inference. Set `GRUG_MODEL_PATH`; deterministic calculations and memory commands work without weights.
- Ninja is optional; the default generator can be used if the preset is adjusted.

## Windows

The checked-in preset targets the installed Visual Studio 2026 Build Tools. Run:

```powershell
cmake --preset default
cmake --build --preset default --parallel 1
ctest --preset default
```

To build the CUDA backend (NVIDIA CUDA Toolkit 13.5.1 is installed on the configured RTX 5060 Ti machine):

```powershell
cmake --preset cuda
cmake --build --preset cuda --parallel 1
ctest --preset cuda
```

The preset compiles for CUDA architecture 12.0 (`sm_120a`) and leaves the default CPU preset unchanged. `tools/run.ps1` prefers the CUDA executable when it exists, adds CUDA's `bin` and `bin\x64` directories for runtime DLL lookup, and falls back to the CPU executable otherwise. CUDA Toolkit 13.1 and newer do not include a display driver; keep the NVIDIA driver installed separately.

Alternatively use `tools/build.ps1` and `tools/test.ps1`. For a different installed MSVC version, supply its generator to CMake manually, such as `-G "Visual Studio 17 2022" -A x64`. In a Developer PowerShell, the regular CMake commands also work with the selected compiler and generator.

## Linux

Install a C++20 compiler and CMake using the distribution's package manager, then:

```sh
cmake -S . -B build -DGRUG_BUILD_TESTS=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
./build/grug
```

CUDA is optional and off by default; set `-DGRUG_ENABLE_CUDA=ON` when configuring to enable it. Set `-DGRUG_ENABLE_LLAMA=OFF` to omit llama.cpp. On Linux, install the SQLite development package as well as the compiler and CMake.
