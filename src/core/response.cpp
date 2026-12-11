#include "grug/core/response.hpp"
#include "grug/reasoning/evaluator.hpp"

#include <cctype>
#include <iomanip>
#include <sstream>
#include <string_view>

namespace grug::core {
namespace {
std::string cpp_quote(std::string_view value) {
    std::ostringstream out;
    for (const unsigned char ch : value) {
        switch (ch) {
        case '\\': out << "\\\\"; break;
        case '"': out << "\\\""; break;
        case '\n': out << "\\n"; break;
        case '\r': out << "\\r"; break;
        case '\t': out << "\\t"; break;
        default:
            if (ch < 0x20) out << "\\x" << std::hex << std::setw(2) << std::setfill('0') << unsigned(ch) << std::dec;
            else out << static_cast<char>(ch);
        }
    }
    return out.str();
}
} // namespace

std::string response_text(const std::string& input, const Personality& personality) {
    const auto result = reasoning::evaluate(input);
    if (result.recognized && result.success) {
        if (personality.tone == "neutral") {
            if (result.answer == "true" || result.answer == "false") return "The result is " + result.answer + ".";
            return "The result is " + result.answer + ".";
        }
        if (result.answer == "true") return "Yep, that's true.";
        if (result.answer == "false") return "Nope, that's false.";
        return "Easy one: " + result.answer + ".";
    }
    if (result.recognized) {
        if (personality.tone == "neutral") return "I could not evaluate that expression: " + result.answer + ".";
        return "Oops, I hit a math snag: " + result.answer + ".";
    }
    if (personality.tone == "neutral")
        return "I am " + personality.name + ", a local prototype. I can evaluate arithmetic and basic Boolean expressions, but I do not have a useful answer for that request yet.";
    return "Hey, I'm " + personality.name + ", a local prototype. I can crunch arithmetic and simple true-or-false checks, but I don't have a useful answer for that one yet.";
}

std::string make_cpp_source(const std::string& text) {
    const auto answer = cpp_quote(text);
    return "#include <iostream>\n\nint main() {\n    std::cout << \"" + answer + "\\n\";\n    return 0;\n}\n";
}

std::string make_cpp_response(const std::string& input, const Personality& personality) {
    return make_cpp_source(response_text(input, personality));
}
} // namespace grug::core
