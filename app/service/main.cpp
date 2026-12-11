#include "grug/core/personality.hpp"
#include "grug/core/response.hpp"
#include "grug/memory/memory_store.hpp"
#include "grug/neural/local_model.hpp"
#include "grug/reasoning/evaluator.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace {
constexpr char base64_alphabet[] =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

std::string base64_encode(const std::string& input) {
    std::string result;
    result.reserve(((input.size() + 2) / 3) * 4);
    std::uint32_t buffer = 0;
    int bits = -6;
    for (const unsigned char byte : input) {
        buffer = (buffer << 8) | byte;
        bits += 8;
        while (bits >= 0) {
            result.push_back(base64_alphabet[(buffer >> bits) & 0x3Fu]);
            bits -= 6;
        }
    }
    if (bits > -6) result.push_back(base64_alphabet[((buffer << 8) >> (bits + 8)) & 0x3Fu]);
    while (result.size() % 4) result.push_back('=');
    return result;
}

std::string base64_decode(const std::string& input) {
    std::array<int, 256> lookup{};
    lookup.fill(-1);
    for (int i = 0; i < 64; ++i)
        lookup[static_cast<unsigned char>(base64_alphabet[i])] = i;

    std::string result;
    result.reserve((input.size() * 3) / 4);
    std::uint32_t buffer = 0;
    int bits = -8;
    for (const unsigned char ch : input) {
        if (ch == '=') break;
        const int value = lookup[ch];
        if (value < 0) throw std::invalid_argument("invalid base64 input");
        buffer = (buffer << 6) | static_cast<std::uint32_t>(value);
        bits += 6;
        if (bits >= 0) {
            result.push_back(static_cast<char>((buffer >> bits) & 0xFFu));
            bits -= 8;
        }
    }
    return result;
}

void emit(const std::string& kind, const std::string& text) {
    std::cout << kind << '\t' << base64_encode(text) << '\n' << std::flush;
}

std::vector<std::string> relevant_memories(grug::memory::MemoryStore* store,
                                           const std::string& query) {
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

std::string context_prompt(const std::vector<std::pair<std::string, std::string>>& history,
                           const std::string& message) {
    if (history.empty()) return message;
    std::ostringstream prompt;
    prompt << "Recent conversation for context only:\n";
    const auto first = history.size() > 8 ? history.size() - 8 : 0;
    for (std::size_t i = first; i < history.size(); ++i)
        prompt << (history[i].first == "user" ? "User: " : "GRUG: ")
               << history[i].second << '\n';
    prompt << "\nLatest message from the user:\n" << message;
    return prompt.str();
}

std::string field_after(const std::string& line, std::size_t offset) {
    return line.substr(offset);
}

bool asks_identity(const std::string& message) {
    auto text = message;
    for (auto& ch : text) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    while (!text.empty() && std::isspace(static_cast<unsigned char>(text.back()))) text.pop_back();
    while (!text.empty() && (text.back() == '?' || text.back() == '.' || text.back() == '!')) text.pop_back();
    while (!text.empty() && std::isspace(static_cast<unsigned char>(text.back()))) text.pop_back();
    return text == "what is your name" || text == "what's your name" ||
           text == "who are you" || text == "introduce yourself";
}
} // namespace

int main() {
    const char* data_env = std::getenv("GRUG_DATA_DIR");
    const char* config_env = std::getenv("GRUG_CONFIG");
    const char* model_env = std::getenv("GRUG_MODEL_PATH");
    const std::filesystem::path data_dir = data_env && *data_env ? data_env : "data";
    const std::filesystem::path config_path = config_env && *config_env ? config_env : "config/personality.conf";
    const std::filesystem::path model_path = model_env && *model_env
        ? model_env : "models/foundation/Qwen3.5-0.8B-Q8_0.gguf";

    auto personality = grug::core::load_personality(config_path);
    grug::neural::LocalModel model(model_path);
    std::unique_ptr<grug::memory::MemoryStore> memory;
    try {
        memory = std::make_unique<grug::memory::MemoryStore>(data_dir / "grug-memory.sqlite3");
    } catch (const std::exception&) {
        // The chat service can still answer without persistent memory.
    }

    std::string status = model.available() ? "Local model ready" : model.status();
#ifdef GRUG_CUDA_BUILD
    if (model.available()) status += " | CUDA-enabled build";
#endif
    emit("READY", status);

    std::vector<std::pair<std::string, std::string>> history;
    std::string line;
    while (std::getline(std::cin, line)) {
        try {
            if (line == "QUIT") break;
            if (line == "CLEAR") {
                history.clear();
                emit("NOTICE", "Fresh chat. What shall we figure out?");
                continue;
            }
            if (line.rfind("MEMORY\t", 0) == 0) {
                const auto separator = line.find('\t', 7);
                if (separator == std::string::npos) throw std::invalid_argument("memory request is incomplete");
                const auto category = line.substr(7, separator - 7);
                const auto content = base64_decode(field_after(line, separator + 1));
                if (!memory) throw std::runtime_error("local memory storage is unavailable");
                if (!grug::memory::valid_category(category)) throw std::invalid_argument("choose a valid memory category");
                if (content.empty()) throw std::invalid_argument("memory text cannot be empty");
                const auto id = memory->remember(category, content);
                emit("NOTICE", "Saved that as " + category + " memory #" + std::to_string(id) + ".");
                continue;
            }
            if (line.rfind("MSG\t", 0) != 0) throw std::invalid_argument("unknown chat-service command");
            const auto message = base64_decode(field_after(line, 4));
            if (message.empty()) throw std::invalid_argument("message cannot be empty");

            std::string answer;
            const auto calculation = grug::reasoning::evaluate(message);
            if (asks_identity(message)) {
                answer = "I'm GRUG, your local sidekick. A small Qwen3.5 model powers me on this computer.";
            } else if (calculation.recognized) {
                answer = grug::core::response_text(message, personality);
            } else if (model.available()) {
                answer = model.generate(context_prompt(history, message), personality,
                                        relevant_memories(memory.get(), message));
                if (answer.empty()) answer = grug::core::response_text(message, personality);
            } else {
                answer = grug::core::response_text(message, personality);
            }

            history.emplace_back("user", message);
            history.emplace_back("assistant", answer);
            if (history.size() > 16) history.erase(history.begin(), history.begin() + 2);
            emit("REPLY", answer);
        } catch (const std::exception& error) {
            emit("ERROR", error.what());
        }
    }
    return 0;
}
