#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace grug::memory {

struct Memory {
    std::int64_t id{};
    std::string category;
    std::string content;
    std::string created_at;
};

class MemoryStore {
public:
    explicit MemoryStore(const std::filesystem::path& database_path);
    ~MemoryStore();
    MemoryStore(const MemoryStore&) = delete;
    MemoryStore& operator=(const MemoryStore&) = delete;

    std::int64_t remember(const std::string& category, const std::string& content);
    std::vector<Memory> list(std::size_t limit = 100) const;
    std::vector<Memory> search(const std::string& query, std::size_t limit = 100) const;
    bool update(std::int64_t id, const std::string& category, const std::string& content);
    bool forget(std::int64_t id);
    void export_jsonl(const std::filesystem::path& output_path) const;

private:
    struct Database;
    Database* database_{};
};

bool valid_category(const std::string& category);

} // namespace grug::memory
