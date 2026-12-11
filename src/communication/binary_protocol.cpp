#include "grug/communication/binary_protocol.hpp"

#include <array>
#include <limits>
#include <stdexcept>

namespace grug::communication {
namespace {
constexpr std::array<std::uint8_t, 4> magic{'G', 'R', 'U', 'G'};
constexpr std::uint8_t version = 1;
constexpr std::uint8_t utf8_encoding = 1;
constexpr std::size_t header_size = 16;
constexpr std::size_t checksum_size = 4;

std::uint32_t crc32(const std::uint8_t* data, std::size_t size) {
    std::uint32_t crc = 0xFFFFFFFFu;
    for (std::size_t i = 0; i < size; ++i) {
        crc ^= data[i];
        for (int bit = 0; bit < 8; ++bit)
            crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
    }
    return ~crc;
}

void append_u32(std::vector<std::uint8_t>& out, std::uint32_t value) {
    for (int shift = 24; shift >= 0; shift -= 8)
        out.push_back(static_cast<std::uint8_t>((value >> shift) & 0xFFu));
}

std::uint32_t read_u32(const std::vector<std::uint8_t>& in, std::size_t at) {
    return (static_cast<std::uint32_t>(in[at]) << 24) |
           (static_cast<std::uint32_t>(in[at + 1]) << 16) |
           (static_cast<std::uint32_t>(in[at + 2]) << 8) |
           static_cast<std::uint32_t>(in[at + 3]);
}
} // namespace

std::vector<std::uint8_t> encode_frame(const Frame& frame) {
    if (frame.payload.size() > std::numeric_limits<std::uint64_t>::max())
        throw std::length_error("payload is too large");
    std::vector<std::uint8_t> out(magic.begin(), magic.end());
    out.push_back(version);
    out.push_back(static_cast<std::uint8_t>(frame.type));
    out.push_back(utf8_encoding);
    out.push_back(0); // reserved flags
    const auto length = static_cast<std::uint64_t>(frame.payload.size());
    for (int shift = 56; shift >= 0; shift -= 8)
        out.push_back(static_cast<std::uint8_t>((length >> shift) & 0xFFu));
    out.insert(out.end(), frame.payload.begin(), frame.payload.end());
    append_u32(out, crc32(out.data(), out.size()));
    return out;
}

Frame decode_frame(const std::vector<std::uint8_t>& bytes) {
    if (bytes.size() < header_size + checksum_size) throw std::runtime_error("frame is truncated");
    for (std::size_t i = 0; i < magic.size(); ++i)
        if (bytes[i] != magic[i]) throw std::runtime_error("invalid protocol identifier");
    if (bytes[4] != version) throw std::runtime_error("unsupported protocol version");
    if (bytes[6] != utf8_encoding) throw std::runtime_error("unsupported payload encoding");
    const auto type = bytes[5];
    if (type < static_cast<std::uint8_t>(MessageType::question) ||
        type > static_cast<std::uint8_t>(MessageType::error))
        throw std::runtime_error("invalid message type");
    std::uint64_t length = 0;
    for (std::size_t i = 8; i < 16; ++i) length = (length << 8) | bytes[i];
    if (length > std::numeric_limits<std::size_t>::max() ||
        static_cast<std::size_t>(length) != bytes.size() - header_size - checksum_size)
        throw std::runtime_error("payload length does not match frame");
    const auto expected = crc32(bytes.data(), bytes.size() - checksum_size);
    const auto actual = read_u32(bytes, bytes.size() - checksum_size);
    if (expected != actual) throw std::runtime_error("checksum mismatch");
    return {static_cast<MessageType>(type),
            {bytes.begin() + static_cast<std::ptrdiff_t>(header_size),
             bytes.end() - static_cast<std::ptrdiff_t>(checksum_size)}};
}

std::string to_bits(const std::vector<std::uint8_t>& bytes) {
    std::string result;
    result.reserve(bytes.size() * 8);
    for (const auto byte : bytes)
        for (int shift = 7; shift >= 0; --shift)
            result.push_back((byte & (1u << shift)) ? '1' : '0');
    return result;
}

std::vector<std::uint8_t> from_bits(std::string_view bits) {
    if (bits.size() % 8 != 0) throw std::runtime_error("bit string length must be a multiple of 8");
    std::vector<std::uint8_t> result;
    result.reserve(bits.size() / 8);
    for (std::size_t i = 0; i < bits.size(); i += 8) {
        std::uint8_t byte = 0;
        for (std::size_t j = 0; j < 8; ++j) {
            const char bit = bits[i + j];
            if (bit != '0' && bit != '1') throw std::runtime_error("bit string may contain only 0 and 1");
            byte = static_cast<std::uint8_t>((byte << 1) | (bit == '1' ? 1 : 0));
        }
        result.push_back(byte);
    }
    return result;
}
} // namespace grug::communication
