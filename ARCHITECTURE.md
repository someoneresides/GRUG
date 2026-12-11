# Architecture

GRUG 0.3 is a C++20 executable backed by a small core library. The terminal owns input/output. The communication library frames payloads independently from response generation. A deterministic expression parser handles numeric precedence, parentheses, comparisons, and basic Boolean logic. A local SQLite adapter stores categorized memory. Name and tone settings load from an owner-editable configuration file. Optional GGUF inference runs through a replaceable `LocalModel` interface backed by pinned llama.cpp; builds without the model still support deterministic reasoning and memory controls.

The wire frame is encoded as bits for display. It contains a four-byte identifier, protocol version, message type, payload encoding, flags, 64-bit big-endian payload length, payload bytes, and CRC-32. Machine-code artifacts are not implemented and must not be confused with this text framing.

The inference layer formats prompts with the model's chat template, passes only explicitly saved memories selected by simple query terms, and returns plain text to the existing response/frame path. Ordinary conversation is not persisted and each prompt is independent; short-term chat context is not implemented. Windows memory uses the Windows SDK `winsqlite3` library; Linux uses the system SQLite CMake package. Qt, training, generated-code execution, and PostgreSQL are not integrated.
