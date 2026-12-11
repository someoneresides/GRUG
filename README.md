# GRUG

Guided Reasoning and Utility Generation. GRUG 0.3 is a local C++20 terminal prototype with an informal personality, deterministic calculations, owner-managed persistent memory, and optional local GGUF inference through llama.cpp.

## Desktop chat

The Windows Qt Quick app is in `dist\GRUG Chat\GRUG Chat.exe`. Double-click it, or run `.\tools\run-chat.cmd` from PowerShell; the `.cmd` launcher works even when PowerShell script execution is restricted. The app talks to GRUG's local CUDA service, uses the existing model and configuration, and stores only explicitly saved memories. See [DESKTOP_APP.md](DESKTOP_APP.md) for setup and rebuild steps.

## Current status

GRUG accepts normal text and sends its response as an eight-bit binary frame. `/decode <bits>` validates and decodes a frame. Its deterministic evaluator handles arithmetic expressions with precedence, parentheses, comparisons, and basic Boolean logic. SQLite memory supports save, list, search, edit, delete, and JSONL export; memories are stored only when explicitly requested. The default voice is informal and can be switched to neutral or renamed. With a configured GGUF model, general prompts are answered locally; without weights, unsupported requests receive an honest capability note. Runtime inference does not call an external AI service.

## Build and run

Requirements: CMake 3.20+, a C++20 compiler, and optionally Ninja. On Windows, use a Visual Studio Developer PowerShell or another configured C++ toolchain.

```powershell
cmake --preset default
cmake --build --preset default --parallel 1
ctest --preset default
.\build-vs\Release\grug.exe
# Or use the launcher script, which sets the project directory automatically:
.\tools\run.ps1
```

The default preset targets the installed Visual Studio 2026 Build Tools and keeps the CPU backend as a portable fallback. On the configured RTX 5060 Ti machine, CUDA 13.5.1 is installed; build the GPU-enabled version with `cmake --preset cuda`, `cmake --build --preset cuda --parallel 1`, and `ctest --preset cuda`. The CUDA preset targets compute capability 12.0. For other CMake generators or Linux, use the commands in [BUILD.md](BUILD.md). First configure fetches pinned llama.cpp unless it already exists under `third_party/llama.cpp`. Place the optional model at the path in `models/README.md` or set `GRUG_MODEL_PATH`. Type `/help` for controls and `/quit` to stop. Memory is stored locally in `data/grug-memory.sqlite3`; use `GRUG_DATA_DIR` to select another directory. Use `GRUG_CONFIG` to point at a different personality file. Build scripts are in `tools/`.

## Project map

- `include/grug/communication` and `src/communication`: protocol framing and bit conversion.
- `src/core`: personality settings and response generation.
- `src/reasoning`: deterministic expression evaluator.
- `src/memory`: local SQLite memory store.
- `app/terminal`: interactive terminal.
- `tests`: protocol, core, and memory checks.
- `MODEL_SELECTION.md`, `MEMORY.md`, `TRAINING.md`, `SECURITY.md`, and `ROADMAP.md`: subsystem notes and remaining work.

See [BUILD.md](BUILD.md), [BINARY_PROTOCOL.md](BINARY_PROTOCOL.md), [MODEL_SELECTION.md](MODEL_SELECTION.md), and [ROADMAP.md](ROADMAP.md).
