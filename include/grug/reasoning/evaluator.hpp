#pragma once

#include <string>

namespace grug::reasoning {
struct Evaluation {
    bool recognized{};
    bool success{};
    std::string answer;
};

Evaluation evaluate(const std::string& input);
}
