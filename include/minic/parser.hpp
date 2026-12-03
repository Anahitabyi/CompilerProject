#pragma once
#include <memory>
#include <string>
#include <vector>

#include "minic/ast.hpp"
#include "minic/scanner.hpp"

namespace minic {

struct ParseError {
    int line;
    int column;
    std::string message;
};

struct ParseResult {
    std::unique_ptr<Program> ast;       // always non-null; partial when errors exist
    std::vector<ParseError> errors;     // all syntax errors found (panic-mode recovery)
};

// Parses a token stream (the last token should be EOF)
ParseResult parse(const std::vector<Token>& tokens);

// S-expression text of a tree
std::string dump(const Node& node);

}
