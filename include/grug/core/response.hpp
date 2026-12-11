#pragma once
#include "grug/core/personality.hpp"
#include <string>

namespace grug::core {
std::string response_text(const std::string& input, const Personality& personality = {});
std::string make_cpp_source(const std::string& text);
std::string make_cpp_response(const std::string& input, const Personality& personality = {});
}
