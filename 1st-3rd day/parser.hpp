#pragma once

#include <stdexcept>
#include <string>
#include <vector>

#include "minic/ast.hpp"
#include "minic/scanner.hpp"

namespace minic {

class SyntaxError : public std::runtime_error {
public:
    SyntaxError(int line, int column, const std::string& message);
    int line() const { return line_; }
    int column() const { return column_; }
    const std::string& message() const { return message_; }
    // "syntax error [line:col]: message"   (agreed error format: stage, line, column, message)
    std::string toString() const;

private:
    int line_;
    int column_;
    std::string message_;
};

class Parser {
public:
    explicit Parser(std::vector<Token> tokens);

    std::unique_ptr<Program> parseProgram();

    ExprPtr parseExpression();

    bool atEnd() const;
    const Token& current() const;
    const std::vector<SyntaxError>& errors() const { return errors_; }

private:
    std::vector<Token> tokens_;
    std::size_t pos_ = 0;
    std::vector<SyntaxError> errors_;

    // token helpers
    const Token& peek(std::size_t ahead = 0) const;
    Token advance();
    bool check(const char* category) const;
    bool match(const char* category);
    Token expect(const char* category, const std::string& what = "");

    // recovery
    void synchronize(std::size_t declStart);

    // declarations
    NodePtr parseTopDecl();
    std::unique_ptr<VarDecl> parseVarDeclRest(const Token& typeTok, TypeKind type, const Token& nameTok);
    ExprPtr parseInitList();

    // expressions (one function per precedence level, lowest first)
    ExprPtr parseBinary(std::size_t level);  // or, and, ==/!=, relational, +/-, * / %
    ExprPtr parseUnary();                    // not  -  ++x  --x
    ExprPtr parsePostfix();                  // x++  x--
    ExprPtr parsePrimary();                  // literal, name, call, index, ( expr )
};

}  // namespace minic
