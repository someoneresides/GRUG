# Model files

Foundation model files belong under `models/foundation/` and are excluded from Git. GRUG does not need an account, hosted endpoint, or API key to load them. The configured default is Qwen3.5-0.8B in GGUF Q8_0 format. See [MODEL_SELECTION.md](../MODEL_SELECTION.md) for provenance and licensing.

Set `GRUG_MODEL_PATH` to use another local GGUF file. If no file is present or the model fails to load, GRUG continues in deterministic-only mode.
