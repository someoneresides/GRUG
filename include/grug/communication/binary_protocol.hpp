#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace grug::communication {

enum class MessageType : std::uint8_t { question = 1, cpp_response = 2, data = 3, error = 4 };

struct Frame {
    MessageType type{};
    std::vector<std::uint8_t> payload;
};

std::vector<std::uint8_t> encode_frame(const Frame& frame);
Frame decode_frame(const std::vector<std::uint8_t>& bytes);
std::string to_bits(const std::vector<std::uint8_t>& bytes);
std::vector<std::uint8_t> from_bits(std::string_view bits);

} // namespace grug::communication
