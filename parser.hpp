// parser.hpp - public interface of the MiniC parser (Person 2).
#pragma once
#include <memory>
#include <string>
#include <vector>

#include "minic/ast.hpp"
#include "minic/scanner.hpp"   // minic::Token { category, lexeme, line, column }

namespace minic {

struct ParseError {
    int line;
    int column;
    std::string message;        // e.g. "expected ';', found '}'"
};

struct ParseResult {
    std::unique_ptr<Program> ast;       // always non-null; partial when errors exist
    std::vector<ParseError> errors;     // all syntax errors found (panic-mode recovery)
};

// Parses a token stream (the last token should be EOF) following MiniC_V8_Parser.bnf.
ParseResult parse(const std::vector<Token>& tokens);

// S-expression text of a tree (format documented in tests/parser_tests.cpp).
std::string dump(const Node& node);

}  // namespace minic
