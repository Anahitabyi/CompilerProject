#include "minic/parser.hpp"

#include <algorithm>

namespace minic {

// ---------------------------------------------------------------- SyntaxError
SyntaxError::SyntaxError(int line, int column, const std::string& message)
    : std::runtime_error("syntax error [" + std::to_string(line) + ":" + std::to_string(column) +
                         "]: " + message),
      line_(line),
      column_(column),
      message_(message) {}

std::string SyntaxError::toString() const { return what(); }

// ------------------------------------------------------------------- helpers
namespace {

SyntaxError errorAt(const Token& t, const std::string& message) {
    return SyntaxError(t.line, t.column, message);
}

std::string describe(const Token& t) {
    if (t.category == "EOF") return "end of input";
    return "'" + t.lexeme + "'";
}

// Human readable name of a token category, used in "expected ..." messages.
std::string categoryText(const std::string& c) {
    static const struct { const char* cat; const char* text; } names[] = {
        {"ASSIGN", "'='"},       {"SEMICOLON", "';'"},  {"COMMA", "','"},
        {"LPAREN", "'('"},       {"RPAREN", "')'"},     {"LBRACK", "'['"},
        {"RBRACK", "']'"},       {"LBRACE", "'{'"},     {"RBRACE", "'}'"},
        {"IDENT", "identifier"}, {"INT_LITERAL", "integer literal"},
        {"STRING_LITERAL", "string literal"},
    };
    for (const auto& n : names)
        if (c == n.cat) return n.text;
    return c;
}

bool startsTopLevelDecl(const std::string& c) {
    return c == "KW_INT" || c == "KW_BOOL" || c == "KW_VOID" || c == "KW_FINAL";
}

// Binary operators by precedence level, lowest first (see docs/grammar.ebnf).
struct OpEntry {
    const char* category;
    BinaryOp op;
};
const std::vector<std::vector<OpEntry>>& levels() {
    static const std::vector<std::vector<OpEntry>> table = {
        {{"KW_OR", BinaryOp::Or}},
        {{"KW_AND", BinaryOp::And}},
        {{"EQ", BinaryOp::Eq}, {"NE", BinaryOp::Ne}},
        {{"LT", BinaryOp::Lt}, {"LE", BinaryOp::Le}, {"GT", BinaryOp::Gt}, {"GE", BinaryOp::Ge}},
        {{"PLUS", BinaryOp::Add}, {"MINUS", BinaryOp::Sub}},
        {{"STAR", BinaryOp::Mul}, {"SLASH", BinaryOp::Div}, {"PERCENT", BinaryOp::Mod}},
    };
    return table;
}

int intValueOf(const Token& t) {
    long long v = 0;
    for (char c : t.lexeme) {
        v = v * 10 + (c - '0');
        if (v > 2147483647LL)
            throw errorAt(t, "integer literal " + t.lexeme + " is too large (maximum is 2147483647)");
    }
    return static_cast<int>(v);
}

}  // namespace

// ------------------------------------------------------------ token handling
Parser::Parser(std::vector<Token> tokens) : tokens_(std::move(tokens)) {
    if (tokens_.empty() || tokens_.back().category != "EOF") {
        int line = tokens_.empty() ? 1 : tokens_.back().line;
        int col = tokens_.empty() ? 1 : tokens_.back().column + static_cast<int>(tokens_.back().lexeme.size());
        tokens_.push_back({"EOF", "", line, col});
    }
}

const Token& Parser::peek(std::size_t ahead) const {
    return tokens_[std::min(pos_ + ahead, tokens_.size() - 1)];
}

Token Parser::advance() {
    Token t = peek();
    if (t.category != "EOF") ++pos_;
    return t;
}

bool Parser::check(const char* category) const { return peek().category == category; }

bool Parser::match(const char* category) {
    if (!check(category)) return false;
    advance();
    return true;
}

Token Parser::expect(const char* category, const std::string& what) {
    if (check(category)) return advance();
    throw errorAt(peek(), "expected " + (what.empty() ? categoryText(category) : what) +
                              " but found " + describe(peek()));
}

bool Parser::atEnd() const { return check("EOF"); }
const Token& Parser::current() const { return peek(); }

// ------------------------------------------------------------------ program
std::unique_ptr<Program> Parser::parseProgram() {
    auto program = std::make_unique<Program>(1, 1);
    while (!atEnd()) {
        std::size_t declStart = pos_;
        try {
            program->decls.push_back(parseTopDecl());
        } catch (const SyntaxError& e) {
            errors_.push_back(e);
            synchronize(declStart);
        }
    }
    return program;
}

// Panic mode: skip tokens until just after a ';' or until a token that can
// start a new top-level declaration.  Always consumes at least one token.
void Parser::synchronize(std::size_t declStart) {
    if (pos_ == declStart && !atEnd()) advance();
    while (!atEnd()) {
        if (check("SEMICOLON")) {
            advance();
            return;
        }
        if (startsTopLevelDecl(peek().category)) return;
        advance();
    }
}

// TopDecl ::= Type IDENT TopRest        (TopRest = FuncRest | VarRest)
NodePtr Parser::parseTopDecl() {
    const Token& t = peek();
    if (t.category == "KW_INT" || t.category == "KW_BOOL") {
        Token typeTok = advance();
        TypeKind type = typeTok.category == "KW_INT" ? TypeKind::Int : TypeKind::Bool;
        Token nameTok = expect("IDENT");
        if (check("LPAREN"))
            throw errorAt(peek(), "function declarations are not supported yet");  // TODO day 9
        return parseVarDeclRest(typeTok, type, nameTok);
    }
    if (t.category == "KW_FINAL")
        throw errorAt(t, "'final' declarations are not supported yet");  // TODO
    if (t.category == "KW_VOID")
        throw errorAt(t, "function declarations are not supported yet");  // TODO day 9
    throw errorAt(t, "expected a declaration but found " + describe(t));
}

// VarRest ::= [ '[' INT_LITERAL ']' ] [ '=' (Expr | InitList) ] ';'
// (the semantic phase checks that an array gets a list and a scalar gets an expression)
std::unique_ptr<VarDecl> Parser::parseVarDeclRest(const Token& typeTok, TypeKind type,
                                                  const Token& nameTok) {
    auto decl = std::make_unique<VarDecl>(typeTok.line, typeTok.column, type, nameTok.lexeme,
                                          nameTok.line, nameTok.column);
    if (match("LBRACK")) {
        Token size = expect("INT_LITERAL", "integer literal as array size");
        decl->isArray = true;
        decl->arraySize = intValueOf(size);
        expect("RBRACK");
    }
    if (match("ASSIGN")) decl->init = check("LBRACE") ? parseInitList() : parseExpression();
    expect("SEMICOLON");
    return decl;
}

// InitList ::= '{' Expr { ',' Expr } '}'
ExprPtr Parser::parseInitList() {
    Token open = expect("LBRACE");
    auto list = std::make_unique<InitList>(open.line, open.column);
    do {
        list->elements.push_back(parseExpression());
    } while (match("COMMA"));
    expect("RBRACE");
    return list;
}

// -------------------------------------------------------------- expressions
ExprPtr Parser::parseExpression() { return parseBinary(0); }

// One loop per level => left associativity (the tail rules of grammar_ll1.bnf).
ExprPtr Parser::parseBinary(std::size_t level) {
    if (level == levels().size()) return parseUnary();
    ExprPtr left = parseBinary(level + 1);
    while (true) {
        const OpEntry* found = nullptr;
        for (const auto& entry : levels()[level]) {
            if (check(entry.category)) {
                found = &entry;
                break;
            }
        }
        if (found == nullptr) break;
        Token opTok = advance();
        ExprPtr right = parseBinary(level + 1);
        left = std::make_unique<BinaryExpr>(opTok.line, opTok.column, found->op, std::move(left),
                                            std::move(right));
    }
    return left;
}

// UnaryExpr ::= ( 'not' | '-' | '++' | '--' ) UnaryExpr | PostfixExpr
// (that the operand of ++/-- is a variable is checked by the semantic phase)
ExprPtr Parser::parseUnary() {
    const std::string c = peek().category;
    UnaryOp op;
    if (c == "KW_NOT") op = UnaryOp::Not;
    else if (c == "MINUS") op = UnaryOp::Neg;
    else if (c == "INC") op = UnaryOp::PreInc;
    else if (c == "DEC") op = UnaryOp::PreDec;
    else return parsePostfix();
    Token opTok = advance();
    ExprPtr operand = parseUnary();
    return std::make_unique<UnaryExpr>(opTok.line, opTok.column, op, std::move(operand));
}

// PostfixExpr ::= Primary [ '++' | '--' ]
ExprPtr Parser::parsePostfix() {
    ExprPtr e = parsePrimary();
    if (check("INC") || check("DEC")) {
        Token opTok = advance();
        UnaryOp op = opTok.category == "INC" ? UnaryOp::PostInc : UnaryOp::PostDec;
        e = std::make_unique<UnaryExpr>(opTok.line, opTok.column, op, std::move(e));
    }
    return e;
}

// Primary ::= INT_LITERAL | STRING_LITERAL | 'true' | 'false'
//           | IDENT [ '(' [ArgList] ')' | '[' Expr ']' ] | '(' Expr ')'
ExprPtr Parser::parsePrimary() {
    const Token& t = peek();
    if (t.category == "INT_LITERAL") {
        Token tok = advance();
        return Literal::Int(tok.line, tok.column, intValueOf(tok));
    }
    if (t.category == "STRING_LITERAL") {
        Token tok = advance();
        std::string text = tok.lexeme;
        if (text.size() >= 2 && text.front() == '"' && text.back() == '"')
            text = text.substr(1, text.size() - 2);
        return Literal::String(tok.line, tok.column, text);
    }
    if (t.category == "KW_TRUE" || t.category == "KW_FALSE") {
        Token tok = advance();
        return Literal::Bool(tok.line, tok.column, tok.category == "KW_TRUE");
    }
    if (t.category == "IDENT") {
        Token name = advance();
        if (match("LPAREN")) {
            auto call = std::make_unique<CallExpr>(name.line, name.column, name.lexeme);
            if (!check("RPAREN")) {
                do {
                    call->args.push_back(parseExpression());
                } while (match("COMMA"));
            }
            expect("RPAREN");
            return call;
        }
        if (match("LBRACK")) {
            ExprPtr index = parseExpression();
            expect("RBRACK");
            return std::make_unique<ArrayAccess>(name.line, name.column, name.lexeme, std::move(index));
        }
        return std::make_unique<Identifier>(name.line, name.column, name.lexeme);
    }
    if (t.category == "LPAREN") {
        advance();
        ExprPtr inner = parseExpression();  // parentheses leave no node in the AST
        expect("RPAREN");
        return inner;
    }
    throw errorAt(t, "expected an expression but found " + describe(t));
}

}  // namespace minic
