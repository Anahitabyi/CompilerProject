#include "minic/scanner.hpp"
#include <iostream>
#include <stdexcept>

using minic::Token;

void check(const std::string& input, const std::vector<Token>& expected) {
    auto actual = minic::scan(input);
    if (actual.size() != expected.size())
        throw std::runtime_error("Unexpected token count for " + input);

    for (std::size_t i = 0; i < actual.size(); ++i) {
        const auto& a = actual[i];
        const auto& e = expected[i];
        if (a.category != e.category || a.lexeme != e.lexeme ||
            a.line != e.line || a.column != e.column)
            throw std::runtime_error(input + " token " + std::to_string(i));
    }

    std::cout << "PASS " << input << "\n";
}

void checkError(const std::string& input, const std::string& expected) {
    try {
        minic::scan(input);
    } catch (const std::runtime_error& error) {
        if (error.what() != expected)
            throw;
        std::cout << "PASS " << expected << "\n";
        return;
    }

    throw std::runtime_error("Expected scanner error for " + input);
}

int main() {
    check("int x = 2;", {
        {"KW_INT", "int", 1, 1}, {"IDENT", "x", 1, 5},
        {"ASSIGN", "=", 1, 7}, {"INT_LITERAL", "2", 1, 9},
        {"SEMICOLON", ";", 1, 10}, {"EOF", "", 1, 11}
    });
    check("if ifx", {
        {"KW_IF", "if", 1, 1}, {"IDENT", "ifx", 1, 4}, {"EOF", "", 1, 7}
    });
    check("a=b", {
        {"IDENT", "a", 1, 1}, {"ASSIGN", "=", 1, 2},
        {"IDENT", "b", 1, 3}, {"EOF", "", 1, 4}
    });
    check("a==b", {
        {"IDENT", "a", 1, 1}, {"EQ", "==", 1, 2},
        {"IDENT", "b", 1, 4}, {"EOF", "", 1, 5}
    });
    check("x++", {
        {"IDENT", "x", 1, 1}, {"INC", "++", 1, 2}, {"EOF", "", 1, 4}
    });
    check("a[12];", {
        {"IDENT", "a", 1, 1}, {"LBRACK", "[", 1, 2},
        {"INT_LITERAL", "12", 1, 3}, {"RBRACK", "]", 1, 5},
        {"SEMICOLON", ";", 1, 6}, {"EOF", "", 1, 7}
    });
    check("a/b", {
        {"IDENT", "a", 1, 1}, {"SLASH", "/", 1, 2},
        {"IDENT", "b", 1, 3}, {"EOF", "", 1, 4}
    });
    check("a/*x*/b", {
        {"IDENT", "a", 1, 1}, {"IDENT", "b", 1, 7}, {"EOF", "", 1, 8}
    });
    check("//x", {{"EOF", "", 1, 4}});
    check("a//x\r\nb", {
        {"IDENT", "a", 1, 1}, {"IDENT", "b", 2, 1}, {"EOF", "", 2, 2}
    });
    check("a/*x\r\n*/b", {
        {"IDENT", "a", 1, 1}, {"IDENT", "b", 2, 3}, {"EOF", "", 2, 4}
    });
    check(R"(print("Hello");)", {
        {"KW_PRINT", "print", 1, 1}, {"LPAREN", "(", 1, 6},
        {"STRING_LITERAL", R"("Hello")", 1, 7}, {"RPAREN", ")", 1, 14},
        {"SEMICOLON", ";", 1, 15}, {"EOF", "", 1, 16}
    });
    check(R"("//")", {{"STRING_LITERAL", R"("//")", 1, 1}, {"EOF", "", 1, 5}});
    check(R"("")", {{"STRING_LITERAL", R"("")", 1, 1}, {"EOF", "", 1, 3}});

    checkError(" /*abc", "Unterminated comment at 1:2");
    checkError("\"abc", "Unterminated string at 1:1");
    checkError("\"abc\n\"", "Unterminated string at 1:1");

    const auto recovered = minic::scanWithRecovery("@#\"bad\r\nx /*");
    const std::vector<std::string> expectedErrors = {
        "Lexical error at 1:1: Invalid character '@'",
        "Lexical error at 1:2: Invalid character '#'",
        "Lexical error at 1:3: Unterminated string",
        "Lexical error at 2:3: Unterminated comment"
    };
    std::vector<std::string> messages;
    for (const auto& error : recovered.errors) {
        messages.push_back(error.format());
    }
    if (messages != expectedErrors || recovered.tokens.size() != 2 ||
        recovered.tokens[0].lexeme != "x" || recovered.tokens[0].line != 2 ||
        recovered.tokens[0].column != 1 || recovered.tokens[1].category != "EOF") {
        throw std::runtime_error("Incorrect scanner recovery");
    }
    checkError("@#", "Unexpected character at 1:1");
}
