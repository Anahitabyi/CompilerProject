#pragma once
#include <string>
#include <vector>

namespace minic {
struct Token {
    std::string category;
    std::string lexeme;
    int line;
    int column;
};

std::vector<Token> scan(const std::string& source);
}
