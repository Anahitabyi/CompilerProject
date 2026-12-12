#include "minic/scanner.hpp"
#include <stdexcept>
#include <unordered_map>

namespace minic {
namespace {
using Table = std::unordered_map<std::string, std::string>;

const Table keywords = {
    {"int", "KW_INT"}, {"bool", "KW_BOOL"}, {"void", "KW_VOID"},
    {"final", "KW_FINAL"}, {"if", "KW_IF"}, {"else", "KW_ELSE"},
    {"while", "KW_WHILE"}, {"for", "KW_FOR"}, {"return", "KW_RETURN"},
    {"print", "KW_PRINT"}, {"true", "KW_TRUE"}, {"false", "KW_FALSE"},
    {"and", "KW_AND"}, {"or", "KW_OR"}, {"not", "KW_NOT"},
    {"break", "KW_BREAK"}, {"continue", "KW_CONTINUE"}
};

const Table symbols = {
    {"=", "ASSIGN"}, {"==", "EQ"}, {"!=", "NE"}, {"<", "LT"},
    {"<=", "LE"}, {">", "GT"}, {">=", "GE"}, {"+", "PLUS"},
    {"-", "MINUS"}, {"*", "STAR"}, {"/", "SLASH"}, {"%", "PERCENT"},
    {"++", "INC"}, {"--", "DEC"}, {"(", "LPAREN"}, {")", "RPAREN"},
    {"[", "LBRACK"}, {"]", "RBRACK"}, {"{", "LBRACE"}, {"}", "RBRACE"},
    {";", "SEMICOLON"}, {",", "COMMA"}
};

bool letter(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
}

bool digit(char c) {
    return c >= '0' && c <= '9';
}
ScanResult scanSource(const std::string& source, bool recover) {
    ScanResult result;

    auto report = [&](int row, int col, const std::string& message) {
        if (!recover) {
            throw std::runtime_error(message + " at " + std::to_string(row) +
                                     ":" + std::to_string(col));
        }
        result.errors.push_back({row, col, message});
    };
    std::size_t pos = 0;
    int line = 1;
    int column = 1;

    auto advance = [&]() {
        char current = source[pos++];
        if (current == '\r' || current == '\n') {
            if (current == '\r' && pos < source.size() && source[pos] == '\n')
                ++pos;
            ++line;
            column = 1;
        } else {
            ++column;
        }
    };

    while (pos < source.size()) {
        char c = source[pos];

        if (c == '\n' || c == '\r' || c == ' ' || c == '\t') {
            advance();
            continue;
        }

        if (source.compare(pos, 2, "//") == 0) {
            while (pos < source.size() && source[pos] != '\r' && source[pos] != '\n')
                advance();
            continue;
        }

        if (source.compare(pos, 2, "/*") == 0) {
            const int startLine = line;
            const int startColumn = column;
            advance();
            advance();

            while (pos < source.size() && source.compare(pos, 2, "*/") != 0)
                advance();

            if (pos == source.size()) {
                report(startLine, startColumn, "Unterminated comment");
                break;
            }

            advance();
            advance();
            continue;
        }

        const auto start = pos;
        std::string category;

        if (letter(c)) {
            do {
                ++pos;
            } while (pos < source.size() && (letter(source[pos]) || digit(source[pos])));
            auto keyword = keywords.find(source.substr(start, pos - start));
            category = keyword == keywords.end() ? "IDENT" : keyword->second;
        } else if (digit(c)) {
            do {
                ++pos;
            } while (pos < source.size() && digit(source[pos]));
            category = "INT_LITERAL";
        } else if (c == '"') {
            ++pos;
            while (pos < source.size() && source[pos] != '"' &&
                   source[pos] != '\n' && source[pos] != '\r')
                ++pos;

            if (pos == source.size() || source[pos] != '"') {
                report(line, column, "Unterminated string");
                column += static_cast<int>(pos - start);
                continue;
            }

            ++pos;
            category = "STRING_LITERAL";
        } else {
            auto symbol = symbols.find(source.substr(pos, 2));
            if (symbol == symbols.end())
                symbol = symbols.find(source.substr(pos, 1));
            if (symbol == symbols.end()) {
                if (recover && c >= ' ' && c <= '~') {
                    report(line, column, "Invalid character '" + std::string(1, c) + "'");
                } else {
                    report(line, column, "Unexpected character");
                }
                advance();
                continue;
            }
            category = symbol->second;
            pos += symbol->first.size();
        }

        result.tokens.push_back({category, source.substr(start, pos - start), line, column});
        column += static_cast<int>(pos - start);
    }

    result.tokens.push_back({"EOF", "", line, column});
    return result;
}
} // namespace

ScanResult scanWithRecovery(const std::string& source) {
    return scanSource(source, true);
}

std::vector<Token> scan(const std::string& source) {
    return scanSource(source, false).tokens;
}
} // namespace minic
