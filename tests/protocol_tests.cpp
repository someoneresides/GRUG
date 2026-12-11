#include "grug/communication/binary_protocol.hpp"
#include <cassert>
#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <vector>

using namespace grug::communication;

template<class F> bool throws(F&& f) {
    try { f(); } catch (const std::exception&) { return true; }
    return false;
}

int main() {
    const std::vector<std::uint8_t> utf8{'A', '\n', 0xC3, 0xA9, 0xF0, 0x9F, 0x8C, 0x8D};
    assert(from_bits(to_bits(utf8)) == utf8);
    assert(from_bits(to_bits({})).empty());
    assert(throws([] { (void)from_bits("010"); }));
    assert(throws([] { (void)from_bits("0000000x"); }));

    const auto empty = decode_frame(encode_frame({MessageType::data, {}}));
    assert(empty.type == MessageType::data && empty.payload.empty());
    std::vector<std::uint8_t> large(128 * 1024);
    for (std::size_t i = 0; i < large.size(); ++i) large[i] = static_cast<std::uint8_t>(i);
    assert(decode_frame(encode_frame({MessageType::data, large})).payload == large);

    auto bytes = encode_frame({MessageType::cpp_response, utf8});
    auto decoded = decode_frame(bytes);
    assert(decoded.type == MessageType::cpp_response && decoded.payload == utf8);
    bytes.back() ^= 1;
    assert(throws([&] { (void)decode_frame(bytes); }));
    bytes = encode_frame({MessageType::data, {1, 2, 3}});
    bytes[4] = 99;
    assert(throws([&] { (void)decode_frame(bytes); }));
    bytes = encode_frame({MessageType::data, {1, 2, 3}});
    bytes[0] ^= 1;
    assert(throws([&] { (void)decode_frame(bytes); }));
    bytes = encode_frame({MessageType::data, {1, 2, 3}});
    bytes[5] = 99;
    assert(throws([&] { (void)decode_frame(bytes); }));
    std::cout << "Protocol tests passed\n";
}
