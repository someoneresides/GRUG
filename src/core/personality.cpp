#include "grug/core/personality.hpp"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <stdexcept>

namespace grug::core {
namespace {
std::string trim(std::string value) {
    const auto first = std::find_if_not(value.begin(), value.end(), [](unsigned char c) { return std::isspace(c); });
    const auto last = std::find_if_not(value.rbegin(), value.rend(), [](unsigned char c) { return std::isspace(c); }).base();
    return first < last ? std::string(first, last) : std::string{};
}
bool valid_name(const std::string& name) {
    if (name.empty() || name.size() > 40) return false;
    return std::all_of(name.begin(), name.end(), [](unsigned char ch) {
        return std::isalnum(ch) || ch == ' ' || ch == '_' || ch == '-';
    });
}
}

Personality load_personality(const std::filesystem::path& path) {
    Personality result;
    std::ifstream input(path);
    std::string line;
    while (std::getline(input, line)) {
        const auto separator = line.find('=');
        if (separator == std::string::npos) continue;
        const auto key = trim(line.substr(0, separator));
        const auto value = trim(line.substr(separator + 1));
        if (key == "name" && valid_name(value)) result.name = value;
        else if (key == "tone" && (value == "informal" || value == "neutral")) result.tone = value;
    }
    return result;
}

void save_personality(const std::filesystem::path& path, const Personality& personality) {
    if (!valid_name(personality.name)) throw std::invalid_argument("name must be 1–40 letters, numbers, spaces, underscores, or hyphens");
    if (personality.tone != "informal" && personality.tone != "neutral")
        throw std::invalid_argument("tone must be informal or neutral");
    if (path.has_parent_path()) std::filesystem::create_directories(path.parent_path());
    std::ofstream output(path, std::ios::binary | std::ios::trunc);
    if (!output) throw std::runtime_error("cannot write personality configuration");
    output << "name=" << personality.name << "\ntone=" << personality.tone << "\n";
    if (!output) throw std::runtime_error("failed while saving personality configuration");
}
} // namespace grug::core
