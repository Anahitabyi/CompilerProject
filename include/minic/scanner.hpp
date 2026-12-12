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

struct ScanResult {
    std::vector<Token> tokens;
    std::vector<std::string> errors;
};

ScanResult scanWithRecovery(const std::string& source);
std::vector<Token> scan(const std::string& source);
}
