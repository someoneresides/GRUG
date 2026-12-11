#pragma once

#include <filesystem>
#include <string>

namespace grug::core {
struct Personality {
    std::string name{"GRUG"};
    std::string tone{"informal"};
};

Personality load_personality(const std::filesystem::path& path);
void save_personality(const std::filesystem::path& path, const Personality& personality);
}
