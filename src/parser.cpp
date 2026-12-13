#include "minic/parser.hpp"

#include <algorithm>
#include <initializer_list>
#include <unordered_map>

namespace minic {
namespace {

struct SyntaxError {};   // thrown after the error has been recorded

const std::unordered_map<std::string, std::string> kPretty = {
    {"IDENT", "identifier"}, {"INT_LITERAL", "integer literal"},
    {"STRING_LITERAL", "string literal"}, {"EOF", "end of file"},
    {"KW_INT", "'int'"}, {"KW_BOOL", "'bool'"}, {"KW_VOID", "'void'"},
    {"KW_FINAL", "'final'"}, {"KW_IF", "'if'"}, {"KW_ELSE", "'else'"},
    {"KW_WHILE", "'while'"}, {"KW_FOR", "'for'"}, {"KW_RETURN", "'return'"},
    {"KW_PRINT", "'print'"}, {"KW_TRUE", "'true'"}, {"KW_FALSE", "'false'"},
    {"KW_AND", "'and'"}, {"KW_OR", "'or'"}, {"KW_NOT", "'not'"},
    {"KW_BREAK", "'break'"}, {"KW_CONTINUE", "'continue'"},
    {"ASSIGN", "'='"}, {"EQ", "'=='"}, {"NE", "'!='"}, {"LT", "'<'"},
    {"LE", "'<='"}, {"GT", "'>'"}, {"GE", "'>='"}, {"PLUS", "'+'"},
    {"MINUS", "'-'"}, {"STAR", "'*'"}, {"SLASH", "'/'"}, {"PERCENT", "'%'"},
    {"INC", "'++'"}, {"DEC", "'--'"}, {"LPAREN", "'('"}, {"RPAREN", "')'"},
    {"LBRACK", "'['"}, {"RBRACK", "']'"}, {"LBRACE", "'{'"}, {"RBRACE", "'}'"},
    {"SEMICOLON", "';'"}, {"COMMA", "','"}};

std::string pretty(const std::string& cat) {
    auto it = kPretty.find(cat);
    return it == kPretty.end() ? cat : it->second;
}

std::string found(const Token& t) {
    if (t.category == "EOF") return "end of file";
    return "'" + t.lexeme + "'";
}

class Parser {
public:
    explicit Parser(const std::vector<Token>& tokens) : toks_(tokens) {
        if (toks_.empty() || toks_.back().category != "EOF") {
            int line = toks_.empty() ? 1 : toks_.back().line;
            int col = toks_.empty() ? 1 : toks_.back().column + 1;
            toks_.push_back({"EOF", "", line, col});
        }
    }

    ParseResult run() {
        ParseResult result;
        result.ast = parseProgram();
        result.errors = std::move(errors_);
        return result;
    }

private:
    std::vector<Token> toks_;
    std::size_t pos_ = 0;
    std::vector<ParseError> errors_;

    // ---------- token helpers ----------
    const Token& cur() const { return toks_[pos_]; }
    bool at(const char* cat) const { return cur().category == cat; }
    bool atAny(std::initializer_list<const char*> cats) const {
        for (const char* c : cats) if (at(c)) return true;
        return false;
    }
    Token advance() {
        Token t = toks_[pos_];
        if (pos_ + 1 < toks_.size()) ++pos_;   // never move past EOF
        return t;
    }
    void report(const Token& t, const std::string& msg) {
        if (!errors_.empty() && errors_.back().line == t.line && errors_.back().column == t.column)
            return;
        errors_.push_back({t.line, t.column, msg});
    }
    [[noreturn]] void fail(const Token& t, const std::string& msg) {
        report(t, msg);
        throw SyntaxError{};
    }
    Token expect(const char* cat) {
        if (!at(cat))
            fail(cur(), "expected " + pretty(cat) + ", found " + found(cur()));
        return advance();
    }

    void expectCloseParen(const char* what) {
        if (at("RPAREN")) { advance(); return; }
        std::string msg;
        if (at("ASSIGN"))
            msg = std::string("expected ')' after ") + what +
                  ", found '=' (assignment is a statement, not an expression; did you mean '=='?)";
        else
            msg = std::string("expected ')' after ") + what + ", found " + found(cur());
        if (at("LBRACE")) { report(cur(), msg); return; }
        fail(cur(), msg);
    }

    void expectSemicolon() {
        if (at("SEMICOLON")) { advance(); return; }
        std::string msg = "expected ';', found " + found(cur());
        bool newLine = pos_ > 0 && toks_[pos_ - 1].line < cur().line;
        if (newLine || atAny({"RBRACE", "EOF"})) { report(cur(), msg); return; }
        fail(cur(), msg);
    }
    template <class T>
    static std::unique_ptr<T> make(const Token& t) {
        auto n = std::make_unique<T>();
        n->line = t.line;
        n->column = t.column;
        return n;
    }

    // ---------- error recovery ----------
    bool isDeclStart() const { return atAny({"KW_INT", "KW_BOOL", "KW_VOID", "KW_FINAL"}); }
    bool isStmtKeyword() const {
        return atAny({"KW_IF", "KW_WHILE", "KW_FOR", "KW_RETURN", "KW_PRINT", "KW_BREAK",
                      "KW_CONTINUE", "KW_INT", "KW_BOOL", "KW_FINAL"});
    }

    void skipOrphanElse() {
        if (at("KW_ELSE")) advance();
    }

    void syncStatement() {
        int depth = 0;
        while (!at("EOF")) {
            if (depth == 0) {
                if (at("SEMICOLON")) { advance(); skipOrphanElse(); return; }
                if (at("RBRACE")) return;
                if (at("KW_ELSE")) { advance(); return; }
                if (isStmtKeyword()) return;
            }
            if (at("LBRACE")) ++depth;
            else if (at("RBRACE")) {
                --depth;
                advance();
                if (depth == 0) {            // the skipped block is now fully closed
                    if (at("SEMICOLON")) advance();   // e.g. the ';' after an initializer list
                    skipOrphanElse();
                    return;
                }
                continue;
            }
            advance();
        }
    }

    void skipForHeader(std::size_t from) {
        int depth = 1;
        for (std::size_t i = from; i < toks_.size(); ++i) {
            const std::string& c = toks_[i].category;
            if (c == "EOF") { pos_ = i; return; }
            if (c == "LPAREN") {
                ++depth;
            } else if (c == "RPAREN") {
                if (--depth == 0) { pos_ = std::max(pos_, i + 1); return; }
            } else if (c == "LBRACE" || c == "RBRACE") {
                pos_ = std::max(pos_, i);
                return;
            }
        }
    }


    bool headerLacksOpenParen() const {
        int depth = 0, semicolons = 0;
        for (std::size_t i = pos_; i < toks_.size(); ++i) {
            const std::string& c = toks_[i].category;
            if (c == "LPAREN") {
                ++depth;
            } else if (c == "RPAREN") {
                if (depth == 0) return true;
                --depth;
            } else if (c == "SEMICOLON" && depth == 0) {
                ++semicolons;
            } else if (c == "RBRACE" || c == "EOF") {
                return false;
            } else if (c == "LBRACE") {
                return atAny({"KW_INT", "KW_BOOL", "IDENT", "SEMICOLON"}) && semicolons >= 2 &&
                       toks_[i - 1].category != "SEMICOLON";
            }
        }
        return false;
    }

    void skipInitList() {
        int depth = 1;
        while (!at("EOF") && !at("SEMICOLON")) {
            if (at("LBRACE")) ++depth;
            else if (at("RBRACE") && --depth == 0) { advance(); return; }
            advance();
        }
    }
    void syncTopLevel() {
        int depth = 0;
        while (!at("EOF")) {
            if (at("LBRACE")) ++depth;
            else if (at("RBRACE")) { --depth; if (depth <= 0) { advance(); return; } }
            else if (at("SEMICOLON") && depth == 0) { advance(); return; }
            else if (depth == 0 && isDeclStart()) return;
            advance();
        }
    }

    // ---------- Program / declarations ----------
    std::unique_ptr<Program> parseProgram() {
        auto prog = make<Program>(cur());
        bool afterStray = false;
        while (!at("EOF")) {
            std::size_t start = pos_;
            std::size_t before = errors_.size();
            bool declStart = isDeclStart();
            try {
                prog->decls.push_back(parseTopLevelDecl());
                afterStray = false;
            } catch (SyntaxError&) {
                if (!declStart) {
                    if (afterStray) errors_.erase(errors_.begin() + before, errors_.end());
                    afterStray = true;
                } else {
                    afterStray = false;
                }
                if (pos_ == start) advance();
                syncTopLevel();
            }
        }
        return prog;
    }

    TypeKind parseType() {
        if (at("KW_INT")) { advance(); return TypeKind::Int; }
        if (at("KW_BOOL")) { advance(); return TypeKind::Bool; }
        fail(cur(), "expected 'int' or 'bool', found " + found(cur()));
    }

    std::unique_ptr<Node> parseTopLevelDecl() {
        if (at("KW_FINAL")) return parseConstDecl();
        if (at("KW_VOID")) {
            Token typeTok = advance();
            Token name = expect("IDENT");
            return parseFuncRest(TypeKind::Void, typeTok, name);
        }
        if (atAny({"KW_INT", "KW_BOOL"})) {
            Token typeTok = cur();
            TypeKind ty = parseType();
            Token name = expect("IDENT");
            if (at("LPAREN")) return parseFuncRest(ty, typeTok, name);   // TopRest -> FuncRest
            return parseVarRest(ty, typeTok, name);                      // TopRest -> VarRest
        }
        fail(cur(), "expected a declaration ('int', 'bool', 'void' or 'final'), found " + found(cur()));
    }

    long long toInt(const Token& t) {
        try {
            return std::stoll(t.lexeme);
        } catch (...) {
            report(t, "integer literal too large");
            return 0;
        }
    }

    // VarRest -> ArraySuffix InitializerOpt SEMICOLON   (after "Type IDENT")
    std::unique_ptr<VarDecl> parseVarRest(TypeKind ty, const Token& typeTok, const Token& name) {
        auto d = make<VarDecl>(typeTok);
        d->type = ty;
        d->name = name.lexeme;
        if (at("LBRACK")) {
            advance();
            Token n = expect("INT_LITERAL");
            d->isArray = true;
            d->arraySize = toInt(n);
            expect("RBRACK");
        }
        if (at("ASSIGN")) {
            advance();
            if (at("LBRACE")) {                       // ArrayInit
                advance();
                d->hasInitList = true;
                try {
                    d->initList.push_back(parseExpr());
                    while (at("COMMA")) { advance(); d->initList.push_back(parseExpr()); }
                    expect("RBRACE");
                } catch (SyntaxError&) {
                    skipInitList();               // never let this list's '}' close an outer block
                    throw;
                }
            } else {
                d->init = parseExpr();
            }
        }
        expectSemicolon();
        return d;
    }

    std::unique_ptr<ConstDecl> parseConstDecl() {
        Token kw = expect("KW_FINAL");
        auto d = make<ConstDecl>(kw);
        d->type = parseType();
        d->name = expect("IDENT").lexeme;
        expect("ASSIGN");
        d->init = parseExpr();
        expectSemicolon();
        return d;
    }

    std::unique_ptr<FunctionDecl> parseFuncRest(TypeKind ret, const Token& typeTok, const Token& name) {
        auto f = make<FunctionDecl>(typeTok);
        f->returnType = ret;
        f->name = name.lexeme;
        expect("LPAREN");
        if (!at("RPAREN")) {
            f->params.push_back(parseParam());
            while (at("COMMA")) { advance(); f->params.push_back(parseParam()); }
        }
        expectCloseParen("parameter list");
        f->body = parseBlock(true);
        return f;
    }

    std::unique_ptr<Param> parseParam() {
        auto p = make<Param>(cur());
        p->type = parseType();
        p->name = expect("IDENT").lexeme;
        return p;
    }

    // ---------- statements ----------
    std::unique_ptr<Block> parseBlock(bool recoverOpen = false) {
        Token open = cur();
        if (at("LBRACE")) {
            advance();
        } else if (recoverOpen && (isStmtKeyword() || isExprStart(cur().category))) {
            report(cur(), "expected '{' before function body, found " + found(cur()));
        } else {
            expect("LBRACE");                 // throws
        }
        auto b = make<Block>(open);
        bool endedByFunction = false;
        while (!at("RBRACE") && !at("EOF")) {
            if (atFunctionStart()) {          // "int g(" cannot start a statement: '}' is missing
                report(cur(), "expected '}' before function '" + toks_[pos_ + 1].lexeme +
                              "': functions cannot be nested");
                endedByFunction = true;
                break;
            }
            std::size_t start = pos_;
            try {
                b->stmts.push_back(parseStatement());
            } catch (SyntaxError&) {
                if (pos_ == start) advance();
                syncStatement();
            }
        }
        if (at("RBRACE")) advance();
        else if (!endedByFunction) report(cur(), "expected '}', found " + found(cur()));
        return b;      // the block (and its function) stays in the tree even if '}' is missing
    }

    // "int g(" / "bool g(" / "void g(": the start of a function declaration.
    bool atFunctionStart() const {
        return atAny({"KW_INT", "KW_BOOL", "KW_VOID"}) && pos_ + 2 < toks_.size() &&
               toks_[pos_ + 1].category == "IDENT" && toks_[pos_ + 2].category == "LPAREN";
    }

    static bool isExprStart(const std::string& c) {
        return c == "IDENT" || c == "INT_LITERAL" || c == "STRING_LITERAL" || c == "KW_TRUE" ||
               c == "KW_FALSE" || c == "LPAREN" || c == "KW_NOT" || c == "MINUS" ||
               c == "INC" || c == "DEC";
    }

    StmtPtr parseStatement() {
        const std::string c = cur().category;
        if (c == "KW_IF") return parseIf();
        if (c == "KW_WHILE") return parseWhile();
        if (c == "KW_FOR") return parseFor();
        if (c == "KW_RETURN") return parseReturn();
        if (c == "KW_PRINT") return parsePrint();
        if (c == "KW_BREAK") {
            auto n = make<BreakStmt>(advance());
            expectSemicolon();
            return n;
        }
        if (c == "KW_CONTINUE") {
            auto n = make<ContinueStmt>(advance());
            expectSemicolon();
            return n;
        }
        if (c == "KW_FINAL") return parseConstDecl();
        if (c == "KW_INT" || c == "KW_BOOL") {
            Token typeTok = cur();
            TypeKind ty = parseType();
            Token name = expect("IDENT");
            if (at("LPAREN"))
                fail(cur(), "unexpected '(': functions cannot be nested (is a '}' missing before this function?)");
            return parseVarRest(ty, typeTok, name);
        }
        if (c == "LBRACE") return parseBlock();
        if (isExprStart(c)) {
            StmtPtr s = parseExprOrAssign();
            expectSemicolon();
            return s;
        }
        fail(cur(), "expected a statement, found " + found(cur()));
    }

    // IfStatement -> KW_IF LPAREN Expr RPAREN Statement ElseOpt     (rule P1)
    StmtPtr parseIf() {
        Token kw = advance();
        auto n = make<IfStmt>(kw);
        expect("LPAREN");
        n->cond = parseExpr();
        expectCloseParen("condition");
        n->thenBranch = parseStatement();
        if (at("KW_ELSE")) {              // greedy: else belongs to the nearest if
            advance();
            n->elseBranch = parseStatement();
        }
        return n;
    }

    StmtPtr parseWhile() {
        Token kw = advance();
        auto n = make<WhileStmt>(kw);
        expect("LPAREN");
        n->cond = parseExpr();
        expectCloseParen("condition");
        n->body = parseStatement();
        return n;
    }

    // ForStmt -> KW_FOR LPAREN ForInitOpt ; ExprOpt ; ForPostOpt RPAREN Statement

    StmtPtr parseFor() {
        Token kw = advance();
        auto n = make<ForStmt>(kw);
        if (at("LPAREN")) {
            advance();
        } else if (headerLacksOpenParen()) {              // "for int i = 0; ...) { }"
            report(cur(), "expected '(' after 'for', found " + found(cur()));
        } else {
            expect("LPAREN");                             // throws
        }
        const std::size_t headerPos = pos_;               // first token of the header
        try {
            // ForInitOpt
            if (atAny({"KW_INT", "KW_BOOL"})) {
                Token typeTok = cur();
                auto d = make<VarDecl>(typeTok);
                d->type = parseType();
                d->name = expect("IDENT").lexeme;
                if (at("ASSIGN")) { advance(); d->init = parseExpr(); }
                n->init = std::move(d);
            } else if (at("IDENT")) {
                Token id = advance();
                ExprPtr target = parseLValueAfterIdent(id);
                expect("ASSIGN");
                auto as = make<AssignStmt>(id);
                as->target = std::move(target);
                as->value = parseExpr();
                n->init = std::move(as);
            }
            expect("SEMICOLON");
            if (!at("SEMICOLON")) n->cond = parseExpr();      // ExprOpt
            expect("SEMICOLON");
            if (!at("RPAREN")) n->post = parseForPost();      // ForPostOpt
            expectCloseParen("for clauses");
        } catch (SyntaxError&) {
            skipForHeader(headerPos);                         // error already recorded
            if (atAny({"RBRACE", "EOF"})) {                   // no body left to parse
                n->body = make<Block>(cur());
                return n;
            }
        }
        n->body = parseStatement();
        return n;
    }

    // LValueTail: after the IDENT was consumed, an optional [ Expr ]
    ExprPtr parseLValueAfterIdent(const Token& id) {
        if (at("LBRACK")) {
            advance();
            auto a = make<ArrayAccess>(id);
            a->name = id.lexeme;
            a->index = parseExpr();
            expect("RBRACK");
            return a;
        }
        auto i = make<Identifier>(id);
        i->name = id.lexeme;
        return i;
    }

    // ForPost -> IDENT LValueTail PostTail | INC IDENT LValueTail | DEC IDENT LValueTail
    // PostTail -> INC | DEC | ASSIGN Expr
    // Only the step forms of the project specification are accepted:
    //   i++  i--  a[k]++  ++i  --i  i = e  a[k] = e      (anything else is a syntax error)
    StmtPtr parseForPost() {
        if (atAny({"INC", "DEC"})) {                       // prefix
            Token op = advance();
            Token id = expect("IDENT");
            ExprPtr target = parseLValueAfterIdent(id);
            auto es = make<ExprStmt>(op);
            es->expr = unary(op, op.category == "INC" ? UnaryOp::PreInc : UnaryOp::PreDec, std::move(target));
            return es;
        }
        if (at("IDENT")) {
            Token id = advance();
            ExprPtr target = parseLValueAfterIdent(id);
            if (atAny({"INC", "DEC"})) {                   // postfix
                Token op = advance();
                auto es = make<ExprStmt>(id);
                es->expr = unary(op, op.category == "INC" ? UnaryOp::PostInc : UnaryOp::PostDec, std::move(target));
                return es;
            }
            if (at("ASSIGN")) {                            // assignment
                advance();
                auto as = make<AssignStmt>(id);
                as->target = std::move(target);
                as->value = parseExpr();
                return as;
            }
            fail(cur(), "expected '++', '--' or '=' after the loop variable, found " + found(cur()));
        }
        fail(cur(), "expected a loop step (i++, i--, ++i, --i or an assignment), found " + found(cur()));
    }

    StmtPtr parseReturn() {
        Token kw = advance();
        auto n = make<ReturnStmt>(kw);
        if (!at("SEMICOLON")) n->value = parseExpr();
        expectSemicolon();
        return n;
    }

    StmtPtr parsePrint() {
        Token kw = advance();
        auto n = make<PrintStmt>(kw);
        n->expr = parseExpr();
        expectSemicolon();
        return n;
    }

    // ExprOrAssign -> Expr AssignTail
    StmtPtr parseExprOrAssign() {
        Token first = cur();
        ExprPtr lhs = parseExpr();
        if (at("ASSIGN")) {
            Token eq = advance();
            bool ok = first.category == "IDENT" &&
                      (lhs->kind == NodeKind::Identifier || lhs->kind == NodeKind::ArrayAccess);
            if (!ok) report(eq, "invalid assignment target");
            ExprPtr rhs = parseExpr();
            if (!ok) {                       // keep the tree well-formed; errors are non-empty anyway
                auto es = make<ExprStmt>(first);
                es->expr = std::move(lhs);
                return es;
            }
            auto as = make<AssignStmt>(first);
            as->target = std::move(lhs);
            as->value = std::move(rhs);
            return as;
        }
        auto es = make<ExprStmt>(first);
        es->expr = std::move(lhs);
        return es;
    }

    // ---------- expressions (each *Tail is a left-to-right loop, rule P3) ----------
    ExprPtr binary(const Token& op, ExprPtr l, ExprPtr r) {
        auto b = make<BinaryExpr>(op);
        b->op = op.lexeme;
        b->left = std::move(l);
        b->right = std::move(r);
        return b;
    }

    ExprPtr parseExpr() { return parseOr(); }

    ExprPtr parseOr() {
        ExprPtr l = parseAnd();
        while (at("KW_OR")) { Token op = advance(); ExprPtr r = parseAnd(); l = binary(op, std::move(l), std::move(r)); }
        return l;
    }
    ExprPtr parseAnd() {
        ExprPtr l = parseEq();
        while (at("KW_AND")) { Token op = advance(); ExprPtr r = parseEq(); l = binary(op, std::move(l), std::move(r)); }
        return l;
    }
    ExprPtr parseEq() {
        ExprPtr l = parseRel();
        while (atAny({"EQ", "NE"})) { Token op = advance(); ExprPtr r = parseRel(); l = binary(op, std::move(l), std::move(r)); }
        return l;
    }
    ExprPtr parseRel() {
        ExprPtr l = parseAdd();
        while (atAny({"LT", "LE", "GT", "GE"})) { Token op = advance(); ExprPtr r = parseAdd(); l = binary(op, std::move(l), std::move(r)); }
        return l;
    }
    ExprPtr parseAdd() {
        ExprPtr l = parseMul();
        while (atAny({"PLUS", "MINUS"})) { Token op = advance(); ExprPtr r = parseMul(); l = binary(op, std::move(l), std::move(r)); }
        return l;
    }
    ExprPtr parseMul() {
        ExprPtr l = parseUnary();
        while (atAny({"STAR", "SLASH", "PERCENT"})) { Token op = advance(); ExprPtr r = parseUnary(); l = binary(op, std::move(l), std::move(r)); }
        return l;
    }

    ExprPtr unary(const Token& op, UnaryOp kind, ExprPtr operand) {
        auto u = make<UnaryExpr>(op);
        u->op = kind;
        u->operand = std::move(operand);
        return u;
    }

    ExprPtr parseUnary() {
        if (at("KW_NOT")) { Token t = advance(); return unary(t, UnaryOp::Not, parseUnary()); }
        if (at("MINUS"))  { Token t = advance(); return unary(t, UnaryOp::Neg, parseUnary()); }
        if (at("INC"))    { Token t = advance(); return unary(t, UnaryOp::PreInc, parseUnary()); }
        if (at("DEC"))    { Token t = advance(); return unary(t, UnaryOp::PreDec, parseUnary()); }
        return parsePostfix();
    }

    // PostfixExpr -> Primary PostfixOpt   (at most ONE postfix operator)
    ExprPtr parsePostfix() {
        ExprPtr p = parsePrimary();
        if (at("INC")) { Token t = advance(); return unary(t, UnaryOp::PostInc, std::move(p)); }
        if (at("DEC")) { Token t = advance(); return unary(t, UnaryOp::PostDec, std::move(p)); }
        return p;
    }

    ExprPtr parsePrimary() {
        if (at("INT_LITERAL") || at("STRING_LITERAL") || at("KW_TRUE") || at("KW_FALSE")) {
            Token t = advance();
            auto l = make<Literal>(t);
            l->text = t.lexeme;
            l->litKind = t.category == "INT_LITERAL" ? Literal::Kind::Int
                       : t.category == "STRING_LITERAL" ? Literal::Kind::String
                       : Literal::Kind::Bool;
            return l;
        }
        if (at("IDENT")) {
            Token id = advance();
            if (at("LPAREN")) {                              // call
                advance();
                auto c = make<CallExpr>(id);
                c->name = id.lexeme;
                if (!at("RPAREN")) {
                    c->args.push_back(parseExpr());
                    while (at("COMMA")) { advance(); c->args.push_back(parseExpr()); }
                }
                expect("RPAREN");
                return c;
            }
            if (at("LBRACK")) {                              // index
                advance();
                auto a = make<ArrayAccess>(id);
                a->name = id.lexeme;
                a->index = parseExpr();
                expect("RBRACK");
                return a;
            }
            auto i = make<Identifier>(id);                   // plain identifier
            i->name = id.lexeme;
            return i;
        }
        if (at("LPAREN")) {
            advance();
            ExprPtr e = parseExpr();
            expect("RPAREN");
            return e;                                        // parentheses leave no node
        }
        fail(cur(), "expected an expression, found " + found(cur()));
    }
};

}

ParseResult parse(const std::vector<Token>& tokens) {
    Parser p(tokens);
    return p.run();
}

}
