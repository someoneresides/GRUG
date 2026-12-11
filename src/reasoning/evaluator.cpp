#include "grug/reasoning/evaluator.hpp"

#include <cctype>
#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <string_view>

namespace grug::reasoning {
namespace {
struct Value {
    double number{};
    bool boolean{};
    bool is_boolean{};
};

class Parser {
public:
    explicit Parser(std::string_view source) : source_(source) {}
    Value parse() {
        const auto result = parse_or();
        spaces();
        if (position_ != source_.size()) throw std::runtime_error("there's extra text after the expression");
        return result;
    }
private:
    std::string_view source_;
    std::size_t position_{};

    void spaces() { while (position_ < source_.size() && std::isspace(static_cast<unsigned char>(source_[position_]))) ++position_; }
    bool take(char ch) { spaces(); if (position_ < source_.size() && source_[position_] == ch) { ++position_; return true; } return false; }
    bool take(std::string_view token) {
        spaces();
        if (source_.substr(position_, token.size()) == token) { position_ += token.size(); return true; }
        return false;
    }
    bool take_word(std::string_view word) {
        spaces();
        if (source_.substr(position_, word.size()) != word) return false;
        const auto end = position_ + word.size();
        if (end < source_.size() && std::isalnum(static_cast<unsigned char>(source_[end]))) return false;
        position_ = end;
        return true;
    }
    static bool truth(Value value) {
        if (!value.is_boolean) throw std::runtime_error("use true or false with AND/OR");
        return value.boolean;
    }
    static Value logical(bool value) { return {0, value, true}; }
    static Value numeric(double value) {
        if (!std::isfinite(value)) throw std::runtime_error("that result is outside the finite number range");
        return {value, false, false};
    }
    Value parse_or() {
        auto left = parse_and();
        while (true) {
            if (!take_word("or")) break;
            const auto right = parse_and();
            left = logical(truth(left) || truth(right));
        }
        return left;
    }
    Value parse_and() {
        auto left = parse_compare();
        while (true) {
            if (!take_word("and")) break;
            const auto right = parse_compare();
            left = logical(truth(left) && truth(right));
        }
        return left;
    }
    Value parse_compare() {
        const auto left = parse_additive();
        if (take("==")) {
            const auto right = parse_additive();
            if (left.is_boolean != right.is_boolean) throw std::runtime_error("comparison types must match");
            return logical(left.is_boolean ? left.boolean == right.boolean : left.number == right.number);
        }
        if (take("!=")) {
            const auto right = parse_additive();
            if (left.is_boolean != right.is_boolean) throw std::runtime_error("comparison types must match");
            return logical(left.is_boolean ? left.boolean != right.boolean : left.number != right.number);
        }
        if (take("<=")) return compare_numeric(left, parse_additive(), [](double a, double b) { return a <= b; });
        if (take(">=")) return compare_numeric(left, parse_additive(), [](double a, double b) { return a >= b; });
        if (take('<')) return compare_numeric(left, parse_additive(), [](double a, double b) { return a < b; });
        if (take('>')) return compare_numeric(left, parse_additive(), [](double a, double b) { return a > b; });
        return left;
    }
    template<class Op> static Value compare_numeric(Value left, Value right, Op op) {
        if (left.is_boolean || right.is_boolean) throw std::runtime_error("use numbers with < or > comparisons");
        return logical(op(left.number, right.number));
    }
    Value parse_additive() {
        auto left = parse_product();
        while (true) {
            if (take('+')) left = numeric(require_number(left) + require_number(parse_product()));
            else if (take('-')) left = numeric(require_number(left) - require_number(parse_product()));
            else break;
        }
        return left;
    }
    Value parse_product() {
        auto left = parse_unary();
        while (true) {
            if (take('*')) left = numeric(require_number(left) * require_number(parse_unary()));
            else if (take('/')) {
                const auto right = require_number(parse_unary());
                if (right == 0) throw std::runtime_error("division by zero is undefined");
                left = numeric(require_number(left) / right);
            } else if (take('%')) {
                const auto right = require_number(parse_unary());
                if (right == 0) throw std::runtime_error("remainder by zero is undefined");
                left = numeric(std::fmod(require_number(left), right));
            } else break;
        }
        return left;
    }
    Value parse_unary() {
        if (take('+')) return numeric(require_number(parse_unary()));
        if (take('-')) return numeric(-require_number(parse_unary()));
        if (take_word("not")) return logical(!truth(parse_unary()));
        return parse_power();
    }
    Value parse_power() {
        auto left = parse_primary();
        if (take('^')) left = numeric(std::pow(require_number(left), require_number(parse_unary())));
        return left;
    }
    Value parse_primary() {
        if (take('(')) {
            auto value = parse_or();
            if (!take(')')) throw std::runtime_error("missing closing parenthesis");
            return value;
        }
        if (take_word("true")) return logical(true);
        if (take_word("false")) return logical(false);
        spaces();
        if (position_ < source_.size()) {
            const char* begin = source_.data() + position_;
            char* end = nullptr;
            const double number = std::strtod(begin, &end);
            if (end != begin) {
                position_ += static_cast<std::size_t>(end - begin);
                return numeric(number);
            }
        }
        throw std::runtime_error("I expected a number, true/false, or a parenthesized expression");
    }
    static double require_number(Value value) {
        if (value.is_boolean) throw std::runtime_error("use a number for this operation");
        return value.number;
    }
};

std::string lower_ascii(std::string value) {
    for (auto& ch : value) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    return value;
}
} // namespace

Evaluation evaluate(const std::string& input) {
    auto expression = lower_ascii(input);
    for (const auto intro : {std::string_view("what is "), std::string_view("what's "),
                             std::string_view("calculate "), std::string_view("compute "),
                             std::string_view("evaluate "), std::string_view("is it true that ")}) {
        if (expression.rfind(intro, 0) == 0) {
            expression.erase(0, intro.size());
            break;
        }
    }
    while (!expression.empty() && std::isspace(static_cast<unsigned char>(expression.back()))) expression.pop_back();
    while (!expression.empty() && (expression.back() == '?' || expression.back() == '.')) expression.pop_back();
    while (!expression.empty() && std::isspace(static_cast<unsigned char>(expression.back()))) expression.pop_back();

    const bool expression_start = !expression.empty() &&
        (std::isdigit(static_cast<unsigned char>(expression.front())) || expression.front() == '.' ||
         expression.front() == '(' || expression.front() == '+' || expression.front() == '-');
    const bool boolean_start = expression.rfind("true", 0) == 0 || expression.rfind("false", 0) == 0 ||
                               expression.rfind("not ", 0) == 0;
    if (!expression_start && !boolean_start) return {};

    try {
        const auto result = Parser(expression).parse();
        if (result.is_boolean) return {true, true, result.boolean ? "true" : "false"};
        std::ostringstream out;
        out << std::setprecision(15) << result.number;
        return {true, true, out.str()};
    } catch (const std::exception& error) {
        return {true, false, error.what()};
    }
}
} // namespace grug::reasoning
