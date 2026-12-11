#include "grug/memory/memory_store.hpp"

#include <cassert>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>

void check(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

int main() {
  try {
    using grug::memory::MemoryStore;
    const auto unique = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto base = std::filesystem::temp_directory_path() / ("grug-memory-" + std::to_string(unique));
    const auto database = base.string() + ".sqlite3";
    const auto exported = base.string() + ".jsonl";
    std::int64_t first_id{};
    {
        MemoryStore store(database);
        first_id = store.remember("semantic", "The user's favorite language is C++.");
        const auto second_id = store.remember("procedural", "Use short, friendly explanations.");
        check(first_id > 0 && second_id > first_id, "SQLite insert IDs were not assigned");
        check(store.list().size() == 2, "memory list did not return both rows");
        check(store.search("favorite language").size() == 1, "literal substring search failed");
        check(store.search("%language_").empty(), "search treated LIKE wildcards as patterns");
        check(store.update(second_id, "training", "Correction: keep tone informal."), "memory update failed");
        check(store.list().front().category == "training", "updated category was not returned");
        check(store.forget(first_id), "memory deletion failed");
        check(!store.forget(first_id), "deleting a missing row reported success");
        store.export_jsonl(exported);
    }
    {
        MemoryStore reopened(database);
        const auto records = reopened.list();
        check(records.size() == 1, "memory did not persist across reopening");
        check(records.front().content == "Correction: keep tone informal.", "reopened content differs");
    }
    std::ifstream input(exported, std::ios::binary);
    std::ostringstream content;
    content << input.rdbuf();
    check(content.str().find("Correction: keep tone informal.") != std::string::npos, "JSONL export missing memory content");
    input.close();
    std::filesystem::remove(database);
    std::filesystem::remove(exported);
    std::cout << "Memory tests passed\n";
  } catch (const std::exception& error) {
    std::cerr << "Memory test failed: " << error.what() << '\n';
    return 1;
  }
}
