#include "grug/memory/memory_store.hpp"

#include <algorithm>
#include <fstream>
#include <memory>
#include <stdexcept>
#include <utility>

#ifdef _WIN32
#include <winsqlite3.h>
#else
#include <sqlite3.h>
#endif

namespace grug::memory {
struct MemoryStore::Database { sqlite3* handle{}; };

namespace {
void check(int code, sqlite3* db, const char* action) {
    if (code != SQLITE_OK && code != SQLITE_DONE && code != SQLITE_ROW)
        throw std::runtime_error(std::string(action) + ": " + sqlite3_errmsg(db));
}

class Statement {
public:
    Statement(sqlite3* db, const char* sql) : db_(db) {
        check(sqlite3_prepare_v2(db, sql, -1, &statement_, nullptr), db, "prepare statement");
    }
    ~Statement() { sqlite3_finalize(statement_); }
    sqlite3_stmt* get() const { return statement_; }
    void text(int index, const std::string& value) {
        check(sqlite3_bind_text(statement_, index, value.c_str(), static_cast<int>(value.size()), SQLITE_TRANSIENT), db_, "bind text");
    }
    void integer(int index, std::int64_t value) {
        check(sqlite3_bind_int64(statement_, index, value), db_, "bind integer");
    }
    bool step() {
        const int result = sqlite3_step(statement_);
        if (result == SQLITE_ROW) return true;
        if (result == SQLITE_DONE) return false;
        check(result, db_, "run statement");
        return false;
    }
private:
    sqlite3* db_{};
    sqlite3_stmt* statement_{};
};

std::string column_text(sqlite3_stmt* statement, int index) {
    const auto* text = sqlite3_column_text(statement, index);
    return text ? reinterpret_cast<const char*>(text) : std::string{};
}

std::string escape_like(const std::string& query) {
    std::string result;
    result.reserve(query.size());
    for (const char ch : query) {
        if (ch == '%' || ch == '_' || ch == '\\') result.push_back('\\');
        result.push_back(ch);
    }
    return result;
}

Memory read_memory(sqlite3_stmt* statement) {
    return {sqlite3_column_int64(statement, 0), column_text(statement, 1),
            column_text(statement, 2), column_text(statement, 3)};
}

std::string json_quote(const std::string& value) {
    std::string result = "\"";
    constexpr char hex[] = "0123456789abcdef";
    for (const unsigned char ch : value) {
        switch (ch) {
        case '"': result += "\\\""; break;
        case '\\': result += "\\\\"; break;
        case '\n': result += "\\n"; break;
        case '\r': result += "\\r"; break;
        case '\t': result += "\\t"; break;
        default:
            if (ch < 0x20) {
                result += "\\u00";
                result.push_back(hex[ch >> 4]);
                result.push_back(hex[ch & 0x0F]);
            } else result.push_back(static_cast<char>(ch));
        }
    }
    result.push_back('"');
    return result;
}

std::vector<Memory> select_memories(sqlite3* db, const char* sql, const std::string* query, std::size_t limit) {
    Statement statement(db, sql);
    int limit_index = 1;
    if (query) {
        statement.text(1, "%" + escape_like(*query) + "%");
        limit_index = 2;
    }
    statement.integer(limit_index, static_cast<std::int64_t>(std::min<std::size_t>(limit, 10000)));
    std::vector<Memory> result;
    while (statement.step()) result.push_back(read_memory(statement.get()));
    return result;
}
} // namespace

bool valid_category(const std::string& category) {
    return category == "episodic" || category == "semantic" || category == "procedural" || category == "training";
}

MemoryStore::MemoryStore(const std::filesystem::path& database_path) : database_(new Database{}) {
    if (database_path.has_parent_path()) std::filesystem::create_directories(database_path.parent_path());
    const auto path = database_path.u8string();
    const int result = sqlite3_open_v2(reinterpret_cast<const char*>(path.c_str()), &database_->handle,
                                       SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE, nullptr);
    if (result != SQLITE_OK) {
        const std::string message = database_->handle ? sqlite3_errmsg(database_->handle) : "unable to allocate SQLite connection";
        if (database_->handle) sqlite3_close(database_->handle);
        delete database_;
        database_ = nullptr;
        throw std::runtime_error("open memory database: " + message);
    }
    char* error = nullptr;
    const char* schema =
        "PRAGMA foreign_keys=ON;"
        "CREATE TABLE IF NOT EXISTS memories ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "category TEXT NOT NULL CHECK(category IN ('episodic','semantic','procedural','training'))," 
        "content TEXT NOT NULL CHECK(length(content) > 0),"
        "created_at TEXT NOT NULL DEFAULT (strftime('%Y-%m-%dT%H:%M:%fZ','now')),"
        "updated_at TEXT NOT NULL DEFAULT (strftime('%Y-%m-%dT%H:%M:%fZ','now')));"
        "CREATE INDEX IF NOT EXISTS memories_category_idx ON memories(category);"
        "CREATE INDEX IF NOT EXISTS memories_created_idx ON memories(id DESC);";
    const int schema_result = sqlite3_exec(database_->handle, schema, nullptr, nullptr, &error);
    if (schema_result != SQLITE_OK) {
        const std::string message = error ? error : sqlite3_errmsg(database_->handle);
        sqlite3_free(error);
        sqlite3_close(database_->handle);
        delete database_;
        database_ = nullptr;
        throw std::runtime_error("initialize memory database: " + message);
    }
}

MemoryStore::~MemoryStore() {
    if (database_) {
        if (database_->handle) sqlite3_close(database_->handle);
        delete database_;
    }
}

std::int64_t MemoryStore::remember(const std::string& category, const std::string& content) {
    if (!valid_category(category)) throw std::invalid_argument("unknown memory category");
    if (content.empty()) throw std::invalid_argument("memory content cannot be empty");
    Statement statement(database_->handle, "INSERT INTO memories(category,content) VALUES(?,?)");
    statement.text(1, category);
    statement.text(2, content);
    (void)statement.step();
    return sqlite3_last_insert_rowid(database_->handle);
}

std::vector<Memory> MemoryStore::list(std::size_t limit) const {
    return select_memories(database_->handle,
        "SELECT id,category,content,created_at FROM memories ORDER BY id DESC LIMIT ?", nullptr, limit);
}

std::vector<Memory> MemoryStore::search(const std::string& query, std::size_t limit) const {
    return select_memories(database_->handle,
        "SELECT id,category,content,created_at FROM memories WHERE content LIKE ? ESCAPE '\\' ORDER BY id DESC LIMIT ?",
        &query, limit);
}

bool MemoryStore::update(std::int64_t id, const std::string& category, const std::string& content) {
    if (!valid_category(category)) throw std::invalid_argument("unknown memory category");
    if (content.empty()) throw std::invalid_argument("memory content cannot be empty");
    Statement statement(database_->handle,
        "UPDATE memories SET category=?,content=?,updated_at=strftime('%Y-%m-%dT%H:%M:%fZ','now') WHERE id=?");
    statement.text(1, category);
    statement.text(2, content);
    statement.integer(3, id);
    (void)statement.step();
    return sqlite3_changes(database_->handle) != 0;
}

bool MemoryStore::forget(std::int64_t id) {
    Statement statement(database_->handle, "DELETE FROM memories WHERE id=?");
    statement.integer(1, id);
    (void)statement.step();
    return sqlite3_changes(database_->handle) != 0;
}

void MemoryStore::export_jsonl(const std::filesystem::path& output_path) const {
    std::ofstream output(output_path, std::ios::binary | std::ios::trunc);
    if (!output) throw std::runtime_error("cannot open memory export destination");
    Statement statement(database_->handle, "SELECT id,category,content,created_at FROM memories ORDER BY id");
    while (statement.step()) {
        const auto memory = read_memory(statement.get());
        output << "{\"id\":" << memory.id << ",\"category\":" << json_quote(memory.category)
               << ",\"content\":" << json_quote(memory.content) << ",\"created_at\":"
               << json_quote(memory.created_at) << "}\n";
    }
    if (!output) throw std::runtime_error("failed while writing memory export");
}

} // namespace grug::memory
