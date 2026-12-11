# Training status

Training is not implemented. The prototype has local inference weights but no training datasets, adapter, scheduler, evaluator, or checkpoints. Future training must remain local, versioned, resource-limited, evaluated against held-out examples, and reversible. llama.cpp inference alone is not a training system. LibTorch or another C++-friendly training path must be researched before implementation; optional adapters must not become a mandatory Python runtime.
