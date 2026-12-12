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

struct LexicalError {
    int line;
    int column;
    std::string message;

    std::string format() const {
        return "Lexical error at " + std::to_string(line) + ":" +
               std::to_string(column) + ": " + message;
    }
};

struct ScanResult {
    std::vector<Token> tokens;
    std::vector<LexicalError> errors;
};

ScanResult scanWithRecovery(const std::string& source);
std::vector<Token> scan(const std::string& source);
}
