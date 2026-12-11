# Memory

GRUG stores only facts or examples explicitly entered with `/remember`; ordinary conversation is not retained automatically. The local SQLite database defaults to `data/grug-memory.sqlite3` and can be relocated with `GRUG_DATA_DIR`. The database is local and contains no credentials or model weights.

Supported persistent categories are episodic, semantic, procedural, and training. Short-term conversational context is not implemented; each prompt is handled independently. `/memories` lists records, `/search <text>` searches literal substrings, `/update <id> <category> <text>` edits a record, `/forget <id>` removes a selected record, and `/export <path>` writes JSON Lines. Owner commands and generated acknowledgements are separate: memory confirmations and results are returned through the binary response protocol.

Automatic memory promotion, deduplication, historical versions, JSONL import, PostgreSQL, and scheduled training are not implemented. SQLite is accessed through a GRUG-owned interface; Windows uses the system SDK's SQLite library and Linux uses a system SQLite package. Retrieval is independent of model weights.
