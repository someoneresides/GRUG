#include "grug/core/personality.hpp"
#include "grug/core/response.hpp"
#include "grug/reasoning/evaluator.hpp"

#include <cassert>
#include <filesystem>
#include <iostream>

int main() {
    using grug::reasoning::evaluate;
    assert(evaluate("What is 2 + 2?").answer == "4");
    assert(evaluate("compute (2 + 3) * 4").answer == "20");
    assert(evaluate("-2^2").answer == "-4");
    assert(evaluate("2^3^2").answer == "512");
    assert(evaluate("10 % 3").answer == "1");
    assert(evaluate("true and not false").answer == "true");
    assert(evaluate("false and true").answer == "false");
    assert(evaluate("true or false").answer == "true");
    assert(evaluate("5 >= 4").answer == "true");
    assert(evaluate("false == false").answer == "true");
    assert(evaluate("2 == 2").answer == "true");
    assert(evaluate("What is (1 + 2) * (3 + 4)?").answer == "21");
    assert(evaluate("What is 1 / 0?").answer.find("division by zero") != std::string::npos);
    assert(evaluate("What is 1 / 0?").recognized && !evaluate("What is 1 / 0?").success);
    assert(!evaluate("Tell me about the moon").recognized);

    grug::core::Personality informal;
    const auto casual = grug::core::response_text("What is 2 + 2?", informal);
    assert(casual == "Easy one: 4.");
    assert(grug::core::response_text("hi", informal).find("Hey, I'm GRUG") == 0);
    informal.name = "Grog";
    informal.tone = "neutral";
    assert(grug::core::response_text("hi", informal).find("I am Grog") == 0);

    const auto path = std::filesystem::temp_directory_path() / "grug-personality-test.conf";
    grug::core::save_personality(path, informal);
    const auto loaded = grug::core::load_personality(path);
    assert(loaded.name == "Grog" && loaded.tone == "neutral");
    std::filesystem::remove(path);
    std::cout << "Core tests passed\n";
}
