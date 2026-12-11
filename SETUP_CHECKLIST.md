# GRUG setup checklist

## Completed

- [x] Read the supplied master prompt and created this project without overwriting existing files.
- [x] Initialized a Git repository on `main`; source has not yet been committed.
- [x] Inspected the machine: Windows build 26300, AMD64 with 24 logical processors, RTX 5060 Ti with 8,151 MiB VRAM, driver 621.47, and 303.2 GB free on C:. The prompt lists 32 GB RAM; direct inspection was blocked by CIM permissions.
- [x] Installed Visual Studio 2026 Build Tools 18.13 with the C++ workload after approval. CMake detects MSVC 19.52 and Windows SDK 10.0.26100.0.
- [x] Confirmed CMake 4.4.4 and Git 2.56.1.
- [x] Added the C++20 terminal app and binary protocol v1 (UTF-8 payload, frame header, length, CRC-32, strict bit conversions, `/decode`). Replies stay binary framed.
- [x] Added deterministic arithmetic/Boolean parsing, including precedence, parentheses, comparisons, modulo, and exponentiation.
- [x] Added informal-by-default personality with persisted `/tone` and `/name` controls.
- [x] Added local SQLite memory with episodic, semantic, procedural, and training categories; CLI save, list, search, update, delete, and JSONL export. Regular conversation is not automatically stored.
- [x] Integrated llama.cpp at pinned commit `1579b02545274244eb159d204218d8dfab37baf0`; CPU inference remains available and the CUDA preset targets the RTX 5060 Ti.
- [x] Selected Qwen3.5-0.8B Q8_0 GGUF (Apache-2.0 source model); see `MODEL_SELECTION.md` and `THIRD_PARTY_LICENSES.md`.
- [x] Added build scripts, configuration, and architecture, security, memory, training, model, roadmap, protocol, and license documentation.
- [x] Passed all three test suites after the latest model integration changes: protocol, core, and SQLite memory.
- [x] Downloaded and verified the 833,590,240-byte Qwen3.5-0.8B Q8_0 GGUF (SHA-256 recorded in `MODEL_SELECTION.md`).
- [x] Loaded the model in GRUG and verified an informal natural-language answer by decoding the response frame. The generated C++ wrapper was inspected only; it was not compiled or run.
- [x] Passed a CLI smoke flow covering persistent memory CRUD/search/export, personality changes, arithmetic, and binary-framed replies.
- [x] Added a continuation prompt in `NEXT_SESSION_PROMPT.md`.

## Verified additional setup

- [x] Reconfigured/rebuilt with static llama.cpp linkage and ran CTest for the current source state.
- [x] Installed NVIDIA CUDA Toolkit 13.5.1 after user approval. Verified `nvcc` 13.5.79, NVIDIA driver 621.47, and RTX 5060 Ti; configured CUDA architecture 12.0 (`sm_120a`).
- [x] Built the CUDA-enabled llama.cpp backend and GRUG executable with the `cuda` preset.
- [x] Passed all three CUDA-preset CTest suites: protocol, core, and SQLite memory.
- [x] Launched GRUG through `tools/run.ps1`; the local model loaded and generated a binary-framed response. While GRUG waited at its prompt, `nvidia-smi` showed RTX 5060 Ti memory rise from about 1.1 GiB baseline to 2.6 GiB, confirming model allocation on the CUDA device.
- [x] Updated the launcher to add CUDA Toolkit `bin` and `bin\x64` to `PATH` for runtime DLL loading.

## Product gaps and owner decisions

- [ ] No training pipeline, Qt UI, PostgreSQL adapter, compiler integration, generated-code execution, or self-development system exists.
- [ ] Short-term conversation context, robust semantic memory retrieval, deduplication, memory history, and JSONL import are not implemented.
- [ ] The generated C++ wrapper is not compiled or executed. Require explicit owner approval before running generated programs.
- [ ] The owner still needs to select a source license for GRUG. RAM was not independently verified.

## Rebuild and verify

From this directory, build and test either backend:

```powershell
cmake --preset default
cmake --build --preset default --parallel 1
ctest --preset default
```

```powershell
cmake --preset cuda
cmake --build --preset cuda --parallel 1
ctest --preset cuda
```

`tools/run.ps1` selects the CUDA executable when built, adds CUDA runtime DLL directories automatically, and falls back to the CPU executable otherwise.
