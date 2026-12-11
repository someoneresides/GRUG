#include "grug/communication/binary_protocol.hpp"
#include "grug/core/personality.hpp"
#include "grug/core/response.hpp"
#include "grug/memory/memory_store.hpp"
#include "grug/neural/local_model.hpp"
#include "grug/reasoning/evaluator.hpp"

#include <cctype>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <memory>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
using grug::communication::Frame;
using grug::communication::MessageType;

void emit_response(const std::string& text) {
    const auto source = grug::core::make_cpp_source(text);
    const Frame frame{MessageType::cpp_response, {source.begin(), source.end()}};
    std::cout << grug::communication::to_bits(grug::communication::encode_frame(frame)) << '\n';
}

std::string joined_memories(const std::vector<grug::memory::Memory>& memories) {
    if (memories.empty()) return "No saved memories found.";
    std::ostringstream output;
    for (const auto& memory : memories)
        output << '#' << memory.id << " [" << memory.category << "] " << memory.content << '\n';
    return output.str();
}

std::vector<std::string> relevant_memories(grug::memory::MemoryStore* store, const std::string& query) {
    if (!store) return {};
    std::vector<std::string> terms;
    std::string word;
    const auto flush = [&] {
        if (word.size() >= 4) terms.push_back(word);
        word.clear();
    };
    for (const unsigned char ch : query) {
        if (std::isalnum(ch)) word.push_back(static_cast<char>(std::tolower(ch)));
        else flush();
    }
    flush();
    std::vector<std::string> result;
    std::set<std::int64_t> found_ids;
    try {
        for (const auto& term : terms) {
            for (const auto& item : store->search(term, 3)) {
                if (found_ids.insert(item.id).second)
                    result.push_back("[" + item.category + "] " + item.content);
                if (result.size() == 5) return result;
            }
        }
    } catch (const std::exception&) {
        return {};
    }
    return result;
}

std::int64_t parse_id(const std::string& text) {
    std::size_t used = 0;
    const auto value = std::stoll(text, &used);
    if (used != text.size() || value < 1) throw std::invalid_argument("memory ID must be a positive integer");
    return value;
}

std::pair<std::string, std::string> split_once(const std::string& text) {
    const auto separator = text.find(' ');
    if (separator == std::string::npos) return {text, {}};
    return {text.substr(0, separator), text.substr(separator + 1)};
}

bool starts_with(const std::string& value, const std::string& prefix) {
    return value.rfind(prefix, 0) == 0;
}

void print_help() {
    std::cout << "Controls (GRUG replies remain binary):\n"
                 "  /decode <bits>             Validate and decode a frame\n"
                 "  /personality, /model       Show configured personality or model status\n"
                 "  /tone informal|neutral     Change and save GRUG's tone\n"
                 "  /name <name>               Change and save GRUG's self-name\n"
                 "  /remember <category> <text> Save episodic, semantic, procedural, or training memory\n"
                 "  /memories                  List saved memories\n"
                 "  /search <text>             Search saved memories\n"
                 "  /update <id> <category> <text>  Edit a saved memory\n"
                 "  /forget <id>               Delete one saved memory\n"
                 "  /export <path>             Export memories as JSON Lines\n"
                 "  /help, /quit               Show controls or exit\n";
}
} // namespace

int main() {
    using namespace grug::communication;
    const char* data_env = std::getenv("GRUG_DATA_DIR");
    const char* config_env = std::getenv("GRUG_CONFIG");
    const std::filesystem::path data_dir = data_env && *data_env ? data_env : "data";
    const std::filesystem::path config_path = config_env && *config_env ? config_env : "config/personality.conf";
    const char* model_env = std::getenv("GRUG_MODEL_PATH");
    const std::filesystem::path model_path = model_env && *model_env ? model_env : "models/foundation/Qwen3.5-0.8B-Q8_0.gguf";

    auto personality = grug::core::load_personality(config_path);
    grug::neural::LocalModel model(model_path);
    std::unique_ptr<grug::memory::MemoryStore> memory;
    try {
        memory = std::make_unique<grug::memory::MemoryStore>(data_dir / "grug-memory.sqlite3");
    } catch (const std::exception& error) {
        std::cerr << "Memory database unavailable; the rest of GRUG can still run: " << error.what() << '\n';
    }

    std::cout << "GRUG 0.3 | local reasoning, memory + model\n"
                 "Hey, I'm running locally. Type /help for controls; /quit exits.\n"
              << (model.available() ? "Local neural model ready.\n" : "Deterministic-only mode: " + model.status() + "\n");
    std::string line;
    while (std::cout << "> " && std::getline(std::cin, line)) {
        if (line == "/quit") break;
        if (line == "/help") { print_help(); continue; }
        if (line.rfind("/decode ", 0) == 0) {
            try {
                const auto frame = decode_frame(from_bits(line.substr(8)));
                std::cout << std::string(frame.payload.begin(), frame.payload.end()) << '\n';
            } catch (const std::exception& error) { std::cerr << "Decode error: " << error.what() << '\n'; }
            continue;
        }
        if (line == "/personality") {
            emit_response("I'm " + personality.name + ", and my tone is set to " + personality.tone + ". You can change either with /name or /tone.");
            continue;
        }
        if (line == "/model") {
            std::cout << (model.available() ? "Local neural model ready: " : "Local neural model unavailable: ")
                      << model.status() << '\n';
            continue;
        }
        if (starts_with(line, "/tone ")) {
            const auto tone = line.substr(6);
            if (tone != "informal" && tone != "neutral") {
                std::cerr << "Tone must be informal or neutral.\n";
                continue;
            }
            auto updated = personality;
            updated.tone = tone;
            try {
                grug::core::save_personality(config_path, updated);
                personality = updated;
                emit_response("Got it. I'll use a " + personality.tone + " tone from here on.");
            } catch (const std::exception& error) { std::cerr << "Config error: " << error.what() << '\n'; }
            continue;
        }
        if (starts_with(line, "/name ")) {
            auto updated = personality;
            updated.name = line.substr(6);
            try {
                grug::core::save_personality(config_path, updated);
                personality = updated;
                emit_response("All right, you can call me " + personality.name + ".");
            } catch (const std::exception& error) { std::cerr << "Config error: " << error.what() << '\n'; }
            continue;
        }
        if (starts_with(line, "/remember ")) {
            const auto [category, content] = split_once(line.substr(10));
            if (!memory) { std::cerr << "Memory is unavailable because its local database could not be opened.\n"; continue; }
            try {
                if (!grug::memory::valid_category(category)) throw std::invalid_argument("category must be episodic, semantic, procedural, or training");
                if (content.empty()) throw std::invalid_argument("memory text cannot be empty");
                const auto id = memory->remember(category, content);
                emit_response("Got it. I saved that as " + category + " memory #" + std::to_string(id) + ".");
            } catch (const std::exception& error) { std::cerr << "Memory error: " << error.what() << '\n'; }
            continue;
        }
        if (line == "/memories") {
            if (!memory) { std::cerr << "Memory is unavailable because its local database could not be opened.\n"; continue; }
            try { emit_response(joined_memories(memory->list())); }
            catch (const std::exception& error) { std::cerr << "Memory error: " << error.what() << '\n'; }
            continue;
        }
        if (starts_with(line, "/search ")) {
            if (!memory) { std::cerr << "Memory is unavailable because its local database could not be opened.\n"; continue; }
            try { emit_response(joined_memories(memory->search(line.substr(8)))); }
            catch (const std::exception& error) { std::cerr << "Memory error: " << error.what() << '\n'; }
            continue;
        }
        if (starts_with(line, "/update ")) {
            if (!memory) { std::cerr << "Memory is unavailable because its local database could not be opened.\n"; continue; }
            try {
                const auto [id_text, remainder] = split_once(line.substr(8));
                const auto [category, content] = split_once(remainder);
                if (!grug::memory::valid_category(category)) throw std::invalid_argument("category must be episodic, semantic, procedural, or training");
                if (content.empty()) throw std::invalid_argument("memory text cannot be empty");
                const auto id = parse_id(id_text);
                emit_response(memory->update(id, category, content)
                    ? "Updated memory #" + std::to_string(id) + "."
                    : "I couldn't find that memory ID.");
            } catch (const std::exception& error) { std::cerr << "Memory error: " << error.what() << '\n'; }
            continue;
        }
        if (starts_with(line, "/forget ")) {
            if (!memory) { std::cerr << "Memory is unavailable because its local database could not be opened.\n"; continue; }
            try {
                const auto id = parse_id(line.substr(8));
                emit_response(memory->forget(id) ? "Done, memory #" + std::to_string(id) + " is deleted." : "I couldn't find that memory ID.");
            } catch (const std::exception& error) { std::cerr << "Memory error: " << error.what() << '\n'; }
            continue;
        }
        if (starts_with(line, "/export ")) {
            if (!memory) { std::cerr << "Memory is unavailable because its local database could not be opened.\n"; continue; }
            try {
                const auto path = std::filesystem::path(line.substr(8));
                if (path.empty()) throw std::invalid_argument("provide an export destination path");
                memory->export_jsonl(path);
                emit_response("Memory backup exported to " + path.string() + ".");
            } catch (const std::exception& error) { std::cerr << "Memory export error: " << error.what() << '\n'; }
            continue;
        }

        std::string answer;
        const auto calculation = grug::reasoning::evaluate(line);
        if (calculation.recognized) {
            answer = grug::core::response_text(line, personality);
        } else if (model.available()) {
            try {
                answer = model.generate(line, personality, relevant_memories(memory.get(), line));
                if (answer.empty()) answer = grug::core::response_text(line, personality);
            } catch (const std::exception& error) {
                std::cerr << "Local inference error: " << error.what() << '\n';
                answer = grug::core::response_text(line, personality);
            }
        } else {
            answer = grug::core::response_text(line, personality);
        }
        const auto source = grug::core::make_cpp_source(answer);
        const Frame frame{MessageType::cpp_response, {source.begin(), source.end()}};
        std::cout << to_bits(encode_frame(frame)) << '\n';
    }
}
