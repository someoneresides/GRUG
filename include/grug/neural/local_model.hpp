#pragma once

#include "grug/core/personality.hpp"

#include <filesystem>
#include <memory>
#include <string>
#include <vector>

namespace grug::neural {
class LocalModel {
public:
    explicit LocalModel(const std::filesystem::path& model_path, std::uint32_t context_tokens = 4096,
                        std::uint32_t output_tokens = 256);
    ~LocalModel();
    LocalModel(const LocalModel&) = delete;
    LocalModel& operator=(const LocalModel&) = delete;

    bool available() const noexcept;
    const std::string& status() const noexcept;
    std::string generate(const std::string& prompt, const core::Personality& personality,
                         const std::vector<std::string>& relevant_memories = {});

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
}
