#include "minic/scanner.hpp"
#include <stdexcept>
#include <unordered_map>

namespace minic {
namespace {
using Table = std::unordered_map<std::string, std::string>;
const Table keywords = {
    {"int","KW_INT"}, {"bool","KW_BOOL"}, {"void","KW_VOID"}, {"final","KW_FINAL"},
    {"if","KW_IF"}, {"else","KW_ELSE"}, {"while","KW_WHILE"}, {"for","KW_FOR"},
    {"return","KW_RETURN"}, {"print","KW_PRINT"}, {"true","KW_TRUE"}, {"false","KW_FALSE"},
    {"and","KW_AND"}, {"or","KW_OR"}, {"not","KW_NOT"}, {"break","KW_BREAK"},
    {"continue","KW_CONTINUE"}
};
const Table symbols = {
    {"=","ASSIGN"}, {"==","EQ"}, {"!=","NE"}, {"<","LT"}, {"<=","LE"},
    {">","GT"}, {">=","GE"}, {"+","PLUS"}, {"-","MINUS"}, {"*","STAR"},
    {"/","SLASH"}, {"%","PERCENT"}, {"++","INC"}, {"--","DEC"},
    {"(","LPAREN"}, {")","RPAREN"}, {"[","LBRACK"}, {"]","RBRACK"},
    {"{","LBRACE"}, {"}","RBRACE"}, {";","SEMICOLON"}, {",","COMMA"}
};
bool letter(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
}
bool digit(char c) { return c >= '0' && c <= '9'; }
}

std::vector<Token> scan(const std::string& source) {
    std::vector<Token> tokens;
    std::size_t pos = 0;
    int line = 1, column = 1;
    while (pos < source.size()) {
        char c = source[pos];
        if (c == '\n' || c == '\r') {
            ++pos;
            if (c == '\r' && pos < source.size() && source[pos] == '\n') ++pos;
            ++line;
            column = 1;
            continue;
        }
        if (c == ' ' || c == '\t') {
            ++pos;
            ++column;
            continue;
        }
        const auto start = pos;
        std::string category;
        if (letter(c)) {
            do { ++pos; } while (pos < source.size() && (letter(source[pos]) || digit(source[pos])));
            auto kw = keywords.find(source.substr(start, pos - start));
            category = kw == keywords.end() ? "IDENT" : kw->second;
        } else if (digit(c)) {
            do { ++pos; } while (pos < source.size() && digit(source[pos]));
            category = "INT_LITERAL";
        } else {
            auto symbol = symbols.find(source.substr(pos, 2));
            if (symbol == symbols.end()) symbol = symbols.find(source.substr(pos, 1));
            if (symbol == symbols.end())
                throw std::runtime_error("Unexpected character at " + std::to_string(line) + ":" + std::to_string(column));
            category = symbol->second;
            pos += symbol->first.size();
        }
        tokens.push_back({category, source.substr(start, pos - start), line, column});
        column += static_cast<int>(pos - start);
    }
    tokens.push_back({"EOF", "", line, column});
    return tokens;
}
}
