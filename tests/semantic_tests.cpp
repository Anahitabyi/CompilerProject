/*Unit tests for the semantic analyzer (days 3 to 9, plus initial values).
The tests build small ASTs BY HAND (without the Lexer and Parser), run the analyzer,
and check the resulting types, symbols and error messages.
Build and run:
g++ -std=c++17 -Iinclude src/symbol.cpp src/semantic.cpp tests/semantic_tests.cpp -o semantic_tests.exe
semantic_tests.exe
Expected output: "all semantic tests passed"*/
#include "minic/semantic.hpp"
#include <cstdio>
#include <memory>
using namespace minic;

// CHECK prints the failing line and counts failures.
static int failed = 0;
#define CHECK(c) do { if (!(c)) { std::printf("FAIL line %d: %s\n", __LINE__, #c); ++failed; } } while (0)

// tiny builders for AST nodes (they keep the tests short) :
// at(): sets the line and column of a node.
template <class T> static std::unique_ptr<T> at(std::unique_ptr<T> n, int line, int col) {
    n->line = line; n->column = col; return n;
}
// integer literal, e.g. lit(5)
static ExprPtr lit(int v) { auto l = std::make_unique<Literal>(); l->text = std::to_string(v); return at(std::move(l), 1, 1); }
// bool literal: blit(true) / blit(false)
static ExprPtr blit(bool v) {
    auto l = std::make_unique<Literal>(); l->litKind = Literal::Kind::Bool; l->text = v ? "true" : "false";
    return at(std::move(l), 1, 1);
}
// identifier, e.g. id("x")
static ExprPtr id(const char* n) { auto i = std::make_unique<Identifier>(); i->name = n; return at(std::move(i), 1, 1); }
// array access, e.g. arr("a", lit(0)) is a[0]
static ExprPtr arr(const char* n, ExprPtr idx) {
    auto a = std::make_unique<ArrayAccess>(); a->name = n; a->index = std::move(idx); return at(std::move(a), 1, 1);
}
// binary expression, e.g. bin("+", lit(1), lit(2)); the operator sits at column 3
static ExprPtr bin(const char* op, ExprPtr l, ExprPtr r) {
    auto b = std::make_unique<BinaryExpr>(); b->op = op; b->left = std::move(l); b->right = std::move(r);
    return at(std::move(b), 1, 3);
}
// unary expression, e.g. un(UnaryOp::Not, blit(true))
static ExprPtr un(UnaryOp op, ExprPtr e) {
    auto u = std::make_unique<UnaryExpr>(); u->op = op; u->operand = std::move(e); return at(std::move(u), 1, 1);
}
// variable declaration: var(TypeKind::Int, "x", lit(1)) is  int x = 1;
static StmtPtr var(TypeKind t, const char* n, ExprPtr init = nullptr, int line = 1, int col = 1) {
    auto d = std::make_unique<VarDecl>(); d->type = t; d->name = n; d->init = std::move(init);
    return at(std::move(d), line, col);
}
// array declaration, optionally with an initializer list
static StmtPtr arrDecl(TypeKind t, const char* n, long long size, std::vector<ExprPtr> list = {}, bool hasList = false) {
    auto d = std::make_unique<VarDecl>(); d->type = t; d->name = n; d->isArray = true; d->arraySize = size;
    d->hasInitList = hasList; d->initList = std::move(list);
    return at(std::move(d), 1, 1);
}
// constant declaration: final <type> <name> = <init>;
static StmtPtr cnst(TypeKind t, const char* n, ExprPtr init) {
    auto d = std::make_unique<ConstDecl>(); d->type = t; d->name = n; d->init = std::move(init);
    return at(std::move(d), 1, 1);
}
// assignment statement: target = value;
static StmtPtr assign(ExprPtr target, ExprPtr value) {
    auto a = std::make_unique<AssignStmt>(); a->target = std::move(target); a->value = std::move(value);
    return at(std::move(a), 2, 1);
}
// Runs statements inside a Block, which acts as a local scope
static void runBlock(SemanticAnalyzer& a, std::vector<StmtPtr> stmts) {
    Block b; b.stmts = std::move(stmts); a.analyzeNode(b);
}
// true if some reported error message contains the given text
static bool hasError(const SemanticAnalyzer& a, const char* sub) {
    for (auto& e : a.errors()) if (e.message.find(sub) != std::string::npos) return true;
    return false;
}

// if statement (the else branch is optional)
static StmtPtr ifs(ExprPtr c, StmtPtr th, StmtPtr el = nullptr) {
    auto s = std::make_unique<IfStmt>(); s->cond = std::move(c); s->thenBranch = std::move(th); s->elseBranch = std::move(el);
    return at(std::move(s), 3, 1);
}
// while statement
static StmtPtr whl(ExprPtr c, StmtPtr body) {
    auto s = std::make_unique<WhileStmt>(); s->cond = std::move(c); s->body = std::move(body); return at(std::move(s), 3, 1);
}
// print statement
static StmtPtr prn(ExprPtr e) { auto s = std::make_unique<PrintStmt>(); s->expr = std::move(e); return at(std::move(s), 3, 5); }
// block { ... }
static StmtPtr blk(std::vector<StmtPtr> v) { auto b = std::make_unique<Block>(); b->stmts = std::move(v); return at(std::move(b), 1, 1); }
// function call expression
static ExprPtr call(const char* n, std::vector<ExprPtr> args = {}) {
    auto c = std::make_unique<CallExpr>(); c->name = n; c->args = std::move(args); return at(std::move(c), 1, 1);
}
// function declaration: return type, name, list of (type, name) parameters, body statements
static std::unique_ptr<FunctionDecl> fn(TypeKind rt, const char* n, std::vector<std::pair<TypeKind, const char*>> ps, std::vector<StmtPtr> body) {
    auto f = std::make_unique<FunctionDecl>(); f->returnType = rt; f->name = n;
    for (auto& p : ps) { auto pr = std::make_unique<Param>(); pr->type = p.first; pr->name = p.second; pr->line = 1; pr->column = 5; f->params.push_back(std::move(pr)); }
    auto b = std::make_unique<Block>(); b->stmts = std::move(body); f->body = std::move(b);
    f->line = 1; f->column = 1; return f;
}

// for statement (any of init / cond / post may be null)
static StmtPtr forS(StmtPtr init, ExprPtr cond, StmtPtr post, StmtPtr body) {
    auto s = std::make_unique<ForStmt>(); s->init = std::move(init); s->cond = std::move(cond);
    s->post = std::move(post); s->body = std::move(body); return at(std::move(s), 3, 1);
}
// expression used as a statement, e.g. i++;
static StmtPtr exprS(ExprPtr e) { auto s = std::make_unique<ExprStmt>(); s->expr = std::move(e); return at(std::move(s), 3, 1); }
// break; and continue;
static StmtPtr brk() { return at(std::make_unique<BreakStmt>(), 4, 5); }
static StmtPtr cont() { return at(std::make_unique<ContinueStmt>(), 4, 5); }
// return; or return <value>;
static StmtPtr ret(ExprPtr v = nullptr) { auto s = std::make_unique<ReturnStmt>(); s->value = std::move(v); return at(std::move(s), 5, 5); }
// string literal (the text must include the quotes)
static ExprPtr strLit(const char* s) {
    auto l = std::make_unique<Literal>(); l->litKind = Literal::Kind::String; l->text = s; return at(std::move(l), 1, 1);
}
// registers a symbol directly in the analyzer's symbol table (skips the AST)
static void declare(SemanticAnalyzer& a, const char* n, const char* t, SymbolKind k = SymbolKind::Variable) {
    Symbol s; s.name = n; s.type = t; s.kind = k; a.symbols().declare(s);
}

int main() {
    //Day 3: expression types :
    { SemanticAnalyzer a;                       // literals
      auto e1 = lit(2); auto e2 = blit(true);
      CHECK(a.typeOf(*e1) == "int" && e1->annotatedType == "int");
      CHECK(a.typeOf(*e2) == "bool"); }

    { SemanticAnalyzer a; auto e = bin(">", lit(2), lit(3));      // 2 > 3 -> bool
      CHECK(a.typeOf(*e) == "bool"); CHECK(a.errors().empty()); }

    { SemanticAnalyzer a; auto e = bin("+", lit(1), blit(true));  // 1 + true -> error
      CHECK(a.typeOf(*e) == "error"); CHECK(a.errors().size() == 1);
      CHECK(hasError(a, "operator '+' requires 'int'"));
      CHECK(a.errors()[0].line == 1 && a.errors()[0].column == 3); }

    { SemanticAnalyzer a; auto e = bin("*", bin("+", lit(2), lit(3)), lit(4));  // (2+3)*4
      CHECK(a.typeOf(*e) == "int"); CHECK(a.errors().empty()); }

    { SemanticAnalyzer a; auto e = bin("and", bin("<", lit(1), lit(2)), un(UnaryOp::Not, blit(false)));
      CHECK(a.typeOf(*e) == "bool"); CHECK(a.errors().empty());
      auto bad = bin("or", lit(1), blit(true)); CHECK(a.typeOf(*bad) == "error"); }

    { SemanticAnalyzer a; auto e1 = bin("==", blit(true), blit(false)); CHECK(a.typeOf(*e1) == "bool");
      auto e2 = bin("==", lit(1), blit(true)); CHECK(a.typeOf(*e2) == "error");
      CHECK(hasError(a, "same type")); }

    { SemanticAnalyzer a; declare(a, "x", "int");               // an identifier is linked to its declaration
      auto e = id("x");
      CHECK(a.typeOf(*e) == "int");
      auto* s = static_cast<const Symbol*>(e->symbol);
      CHECK(s && s == a.symbols().lookup("x")); }

    { SemanticAnalyzer a; auto e = id("zzz");                   // undeclared name
      CHECK(a.typeOf(*e) == "error"); CHECK(hasError(a, "undeclared identifier 'zzz'")); }

    { SemanticAnalyzer a; declare(a, "x", "int");               // one error only, no cascading errors
      auto e = bin("+", bin("+", id("x"), id("nope")), lit(1));
      a.typeOf(*e); CHECK(a.errors().size() == 1); }

    { SemanticAnalyzer a; auto e = un(UnaryOp::Neg, blit(true));
      CHECK(a.typeOf(*e) == "error"); CHECK(hasError(a, "operator '-'")); }

    { SemanticAnalyzer a; auto e = lit(0); static_cast<Literal&>(*e).text = "99999999999";
      CHECK(a.typeOf(*e) == "error"); CHECK(hasError(a, "too large")); }

    { SemanticAnalyzer a;                                       // 5++ and ++ on a bool
      auto e = un(UnaryOp::PostInc, lit(5)); CHECK(a.typeOf(*e) == "error"); CHECK(hasError(a, "must be a variable"));
      declare(a, "b", "bool"); auto e2 = un(UnaryOp::PreInc, id("b"));
      CHECK(a.typeOf(*e2) == "error"); CHECK(hasError(a, "requires 'int'")); }

    // Day 4: declarations and assignment :
    { SemanticAnalyzer a; std::vector<StmtPtr> v;               // bool x = 1;  -> error
      v.push_back(var(TypeKind::Bool, "x", lit(1))); runBlock(a, std::move(v));
      CHECK(a.errors().size() == 1); CHECK(hasError(a, "cannot assign 'int' to 'bool'")); }

    { SemanticAnalyzer a; std::vector<StmtPtr> v;               // int x = 2 > 3;  -> error
      v.push_back(var(TypeKind::Int, "x", bin(">", lit(2), lit(3)))); runBlock(a, std::move(v));
      CHECK(hasError(a, "cannot assign 'bool' to 'int'")); }

    { SemanticAnalyzer a; std::vector<StmtPtr> v;               // bool b = true; int y = b + 1;  -> error
      v.push_back(var(TypeKind::Bool, "b", blit(true)));
      v.push_back(var(TypeKind::Int, "y", bin("+", id("b"), lit(1)))); runBlock(a, std::move(v));
      CHECK(hasError(a, "operator '+'")); }

    { SemanticAnalyzer a; std::vector<StmtPtr> v;               // int x = 10; x = 20;  -> OK
      v.push_back(var(TypeKind::Int, "x", lit(10))); v.push_back(assign(id("x"), lit(20)));
      runBlock(a, std::move(v)); CHECK(a.errors().empty()); }

    { SemanticAnalyzer a; std::vector<StmtPtr> v;               // final int x = 10; x = 20;  -> error
      v.push_back(cnst(TypeKind::Int, "x", lit(10))); v.push_back(assign(id("x"), lit(20)));
      runBlock(a, std::move(v));
      CHECK(a.errors().size() == 1); CHECK(hasError(a, "cannot assign to constant 'x'")); }

    { SemanticAnalyzer a; std::vector<StmtPtr> v;               // x = true while x is an int
      v.push_back(var(TypeKind::Int, "x")); v.push_back(assign(id("x"), blit(true)));
      runBlock(a, std::move(v)); CHECK(hasError(a, "cannot assign 'bool' to 'int'")); }

    { SemanticAnalyzer a; std::vector<StmtPtr> v;               // assignment to an undeclared name
      v.push_back(assign(id("q"), lit(1))); runBlock(a, std::move(v));
      CHECK(a.errors().size() == 1); CHECK(hasError(a, "undeclared identifier 'q'")); }

    { SemanticAnalyzer a; std::vector<StmtPtr> v;               // redefinition
      v.push_back(var(TypeKind::Int, "x", nullptr, 1, 5)); v.push_back(var(TypeKind::Bool, "x", nullptr, 2, 5));
      runBlock(a, std::move(v));
      CHECK(a.errors().size() == 1); CHECK(hasError(a, "redefinition of 'x'")); CHECK(hasError(a, "1:5")); }

    { SemanticAnalyzer a; std::vector<StmtPtr> inner;           // shadowing is allowed and the outer x stays intact
      inner.push_back(var(TypeKind::Bool, "x", blit(true)));
      auto blk = std::make_unique<Block>(); blk->stmts = std::move(inner);
      std::vector<StmtPtr> v;
      v.push_back(var(TypeKind::Int, "x", lit(1))); v.push_back(std::move(blk));
      v.push_back(assign(id("x"), lit(5)));                      // the outer x is still an int
      runBlock(a, std::move(v)); CHECK(a.errors().empty()); }

    { SemanticAnalyzer a; std::vector<StmtPtr> v;               // int x = x;  (x is not declared yet)
      v.push_back(var(TypeKind::Int, "x", id("x"))); runBlock(a, std::move(v));
      CHECK(hasError(a, "variable 'x' used before declaration")); }

    { SemanticAnalyzer a; std::vector<StmtPtr> v;               // array with an initializer list
      std::vector<ExprPtr> ok; ok.push_back(lit(1)); ok.push_back(lit(2)); ok.push_back(lit(3));
      v.push_back(arrDecl(TypeKind::Int, "a", 3, std::move(ok), true));
      v.push_back(assign(arr("a", lit(0)), lit(9)));
      runBlock(a, std::move(v)); CHECK(a.errors().empty());
      auto* s = a.symbols().lookup("a"); CHECK(s == nullptr); }  // not visible after the block ends

    { SemanticAnalyzer a; std::vector<StmtPtr> v;               // list too long, wrong element type, bool index, array used without an index
      std::vector<ExprPtr> big; big.push_back(lit(1)); big.push_back(lit(2)); big.push_back(lit(3));
      v.push_back(arrDecl(TypeKind::Int, "a", 2, std::move(big), true));
      std::vector<ExprPtr> badT; badT.push_back(blit(true));
      v.push_back(arrDecl(TypeKind::Int, "b", 2, std::move(badT), true));
      v.push_back(assign(arr("a", blit(true)), lit(1)));
      v.push_back(assign(id("a"), lit(1)));
      runBlock(a, std::move(v));
      CHECK(hasError(a, "too many initializers")); CHECK(hasError(a, "cannot assign 'bool' to 'int'"));
      CHECK(hasError(a, "array index must be 'int'")); CHECK(hasError(a, "used without an index")); }

    { SemanticAnalyzer a; Program p;                            // global: the initial value must be constant
      p.decls.push_back(var(TypeKind::Int, "g", bin("+", lit(1), lit(2))));
      p.decls.push_back(var(TypeKind::Int, "h", id("g")));       // not constant
      p.decls.push_back(cnst(TypeKind::Bool, "k", blit(true)));
      CHECK(!a.analyze(p)); CHECK(a.errors().size() == 1); CHECK(hasError(a, "constant expression"));
      CHECK(a.symbols().lookup("k")->isFinal()); }

    { SemanticAnalyzer a; auto e = SemanticError{4, 9, "cannot assign 'int' to 'bool'"};   // error message format
      CHECK(e.format() == "Semantic error at 4:9: cannot assign 'int' to 'bool'"); }


    // Day 5 (hand-built tree of the demo program) :
    { SemanticAnalyzer a; Program p;                  // void demo() { int x = 2 + 3; print(x); }
      std::vector<StmtPtr> body;
      body.push_back(var(TypeKind::Int, "x", bin("+", lit(2), lit(3))));
      body.push_back(prn(id("x")));
      p.decls.push_back(fn(TypeKind::Void, "demo", {}, std::move(body)));
      CHECK(a.analyze(p));
      auto* f = static_cast<FunctionDecl*>(p.decls[0].get());
      auto* vd = static_cast<VarDecl*>(f->body->stmts[0].get());
      auto* pr = static_cast<PrintStmt*>(f->body->stmts[1].get());
      CHECK(vd->init->annotatedType == "int");                       // the sum has type int
      CHECK(pr->expr->annotatedType == "int");
      auto* s = static_cast<const Symbol*>(pr->expr->symbol);        // x is linked to its declaration
      CHECK(s && s->name == "x" && s->line == 1 && s->type == "int"); }

    { SemanticAnalyzer a; Program p;                  // second version: bool x = 2 + 3;
      std::vector<StmtPtr> body;
      body.push_back(var(TypeKind::Bool, "x", bin("+", lit(2), lit(3))));
      body.push_back(prn(id("x")));
      p.decls.push_back(fn(TypeKind::Void, "demo", {}, std::move(body)));
      CHECK(!a.analyze(p)); CHECK(a.errors().size() == 1);
      CHECK(hasError(a, "cannot assign 'int' to 'bool'")); }

    // Day 6: conditions, scopes, functions
    { SemanticAnalyzer a; std::vector<StmtPtr> v;     // if (1) -> error ; if (x > 0) -> OK
      v.push_back(var(TypeKind::Int, "x", lit(1)));
      v.push_back(ifs(lit(1), blk({})));
      v.push_back(ifs(bin(">", id("x"), lit(0)), blk({})));
      runBlock(a, std::move(v));
      CHECK(a.errors().size() == 1); CHECK(hasError(a, "condition of 'if' must be 'bool', got 'int'")); }

    { SemanticAnalyzer a; std::vector<StmtPtr> v;     // while (x) with an int x -> error ; while (b) -> OK
      v.push_back(var(TypeKind::Int, "x", lit(1))); v.push_back(var(TypeKind::Bool, "b", blit(true)));
      v.push_back(whl(id("x"), blk({}))); v.push_back(whl(id("b"), blk({})));
      runBlock(a, std::move(v));
      CHECK(a.errors().size() == 1); CHECK(hasError(a, "condition of 'while'")); }

    { SemanticAnalyzer a; std::vector<StmtPtr> v;     // undeclared condition: only the undeclared error, not a condition error
      v.push_back(ifs(id("nope"), blk({})));
      runBlock(a, std::move(v));
      CHECK(a.errors().size() == 1); CHECK(hasError(a, "undeclared")); }

    { SemanticAnalyzer a; std::vector<StmtPtr> v;     // else if and else, bodies without braces
      v.push_back(var(TypeKind::Int, "x", lit(1)));
      v.push_back(ifs(bin(">", id("x"), lit(0)), assign(id("x"), lit(2)),
                      ifs(bin("<", id("x"), lit(0)), assign(id("x"), lit(3)), assign(id("x"), lit(4)))));
      runBlock(a, std::move(v)); CHECK(a.errors().empty()); }

    { SemanticAnalyzer a; std::vector<StmtPtr> v;     // if (c) int y = 1;  -> y only lives in the implicit scope
      v.push_back(var(TypeKind::Bool, "c", blit(true)));
      v.push_back(ifs(id("c"), var(TypeKind::Int, "y", lit(1))));
      v.push_back(assign(id("y"), lit(2)));
      runBlock(a, std::move(v));
      CHECK(a.errors().size() == 1); CHECK(hasError(a, "undeclared identifier 'y'")); }

    { SemanticAnalyzer a; std::vector<StmtPtr> v;     // y inside a brace-less while body shadows the outer x
      v.push_back(var(TypeKind::Int, "x", lit(1))); v.push_back(var(TypeKind::Bool, "c", blit(true)));
      v.push_back(whl(id("c"), var(TypeKind::Bool, "x", blit(false))));
      v.push_back(assign(id("x"), lit(7)));
      runBlock(a, std::move(v)); CHECK(a.errors().empty()); }

    { SemanticAnalyzer a; Program p;                  // a parameter lives in the function scope and is hidden afterwards
      std::vector<StmtPtr> body; body.push_back(prn(id("n")));
      p.decls.push_back(fn(TypeKind::Void, "f", {{TypeKind::Int, "n"}}, std::move(body)));
      p.decls.push_back(var(TypeKind::Int, "g", lit(1)));
      CHECK(a.analyze(p));
      CHECK(a.symbols().lookup("n") == nullptr);
      auto* fs = a.symbols().lookup("f");
      CHECK(fs && fs->isFunction() && fs->type == "void" && fs->paramTypes.size() == 1 && fs->paramTypes[0] == "int"); }

    { SemanticAnalyzer a; Program p;                  // declaring the parameter again in the body -> error
      std::vector<StmtPtr> body; body.push_back(var(TypeKind::Int, "n"));
      p.decls.push_back(fn(TypeKind::Void, "f", {{TypeKind::Int, "n"}}, std::move(body)));
      CHECK(!a.analyze(p)); CHECK(hasError(a, "redefinition of 'n'")); }

    { SemanticAnalyzer a; Program p;                  // two parameters with the same name and two functions with the same name
      p.decls.push_back(fn(TypeKind::Void, "f", {{TypeKind::Int, "n"}, {TypeKind::Bool, "n"}}, {}));
      p.decls.push_back(fn(TypeKind::Int, "f", {}, {}));
      CHECK(!a.analyze(p)); CHECK(a.errors().size() == 2); }

    { SemanticAnalyzer a; Program p;                  // recursive function: fact is registered before its body is analyzed
      std::vector<ExprPtr> args; args.push_back(bin("-", id("n"), lit(1)));
      std::vector<StmtPtr> body;
      body.push_back(var(TypeKind::Int, "r", bin("*", id("n"), call("fact", std::move(args)))));
      p.decls.push_back(fn(TypeKind::Int, "fact", {{TypeKind::Int, "n"}}, std::move(body)));
      CHECK(a.analyze(p));
      auto* f = static_cast<FunctionDecl*>(p.decls[0].get());
      auto* vd = static_cast<VarDecl*>(f->body->stmts[0].get());
      auto* m = static_cast<BinaryExpr*>(vd->init.get());
      CHECK(m->annotatedType == "int" && m->right->annotatedType == "int");
      auto* cs = static_cast<const Symbol*>(m->right->symbol);
      CHECK(cs && cs->isFunction() && cs->name == "fact"); }

    { SemanticAnalyzer a; Program p;                  // using a function name as a variable, and calling a non-function
      p.decls.push_back(fn(TypeKind::Void, "f", {}, {}));
      p.decls.push_back(var(TypeKind::Int, "x", lit(1)));
      std::vector<StmtPtr> body;
      body.push_back(prn(id("f"))); body.push_back(prn(call("x")));
      p.decls.push_back(fn(TypeKind::Void, "g", {}, std::move(body)));
      CHECK(!a.analyze(p)); CHECK(hasError(a, "is a function, not a variable")); CHECK(hasError(a, "'x' is not a function")); }

    // Day 7: for / break / continue 
    { SemanticAnalyzer a; std::vector<StmtPtr> v;     // for (int i = 0; i < 3; i++) print(i);  then using i after the loop
      v.push_back(forS(var(TypeKind::Int, "i", lit(0)), bin("<", id("i"), lit(3)),
                       exprS(un(UnaryOp::PostInc, id("i"))), prn(id("i"))));
      v.push_back(prn(id("i")));
      runBlock(a, std::move(v));
      CHECK(a.errors().size() == 1); CHECK(hasError(a, "undeclared identifier 'i'")); }

    { SemanticAnalyzer a; std::vector<StmtPtr> v;     // for (;;) {}  and  for (i = 0; ; i = i + 1)
      v.push_back(var(TypeKind::Int, "i"));
      v.push_back(forS(nullptr, nullptr, nullptr, blk({})));
      v.push_back(forS(assign(id("i"), lit(0)), nullptr, assign(id("i"), bin("+", id("i"), lit(1))), blk({})));
      runBlock(a, std::move(v)); CHECK(a.errors().empty()); }

    { SemanticAnalyzer a; std::vector<StmtPtr> v;     // an int condition in for -> error
      v.push_back(forS(nullptr, lit(1), nullptr, blk({})));
      runBlock(a, std::move(v)); CHECK(hasError(a, "condition of 'for' must be 'bool'")); }

    { SemanticAnalyzer a; std::vector<StmtPtr> v;     // incompatible assignment in init and ++ on a bool in post
      v.push_back(var(TypeKind::Bool, "b", blit(true)));
      v.push_back(forS(var(TypeKind::Bool, "k", lit(0)), nullptr, exprS(un(UnaryOp::PostInc, id("b"))), blk({})));
      runBlock(a, std::move(v));
      CHECK(hasError(a, "cannot assign 'int' to 'bool'")); CHECK(hasError(a, "requires 'int'")); }

    { SemanticAnalyzer a; std::vector<StmtPtr> v;     // i++ on a final constant in post
      v.push_back(cnst(TypeKind::Int, "c", lit(1)));
      v.push_back(forS(nullptr, nullptr, exprS(un(UnaryOp::PostInc, id("c"))), blk({})));
      runBlock(a, std::move(v)); CHECK(hasError(a, "cannot assign to constant 'c'")); }

    { SemanticAnalyzer a; std::vector<StmtPtr> v;     // brace-less body variable with the same name as the header variable: shadowing is allowed
      v.push_back(forS(var(TypeKind::Int, "i", lit(0)), nullptr, nullptr, var(TypeKind::Bool, "i", blit(true))));
      runBlock(a, std::move(v)); CHECK(a.errors().empty()); }

    { SemanticAnalyzer a; std::vector<StmtPtr> v;     // break / continue outside and inside loops
      v.push_back(brk()); v.push_back(cont());
      std::vector<StmtPtr> in; in.push_back(brk()); in.push_back(cont());
      v.push_back(forS(nullptr, nullptr, nullptr, blk(std::move(in))));
      v.push_back(var(TypeKind::Bool, "c", blit(true)));
      std::vector<StmtPtr> w; w.push_back(ifs(id("c"), brk()));          // inside an if inside a while
      v.push_back(whl(id("c"), blk(std::move(w))));
      v.push_back(brk());                                                 // after the loop we are outside again
      runBlock(a, std::move(v));
      CHECK(a.errors().size() == 3); CHECK(hasError(a, "'break' outside of a loop")); CHECK(hasError(a, "'continue' outside of a loop")); }

    // Day 8: arrays 
    { SemanticAnalyzer a; std::vector<StmtPtr> v;     // shorter list is allowed, bool array, index given by an expression
      std::vector<ExprPtr> l1; l1.push_back(lit(1));
      v.push_back(arrDecl(TypeKind::Int, "a", 3, std::move(l1), true));
      std::vector<ExprPtr> l2; l2.push_back(blit(true)); l2.push_back(blit(false));
      v.push_back(arrDecl(TypeKind::Bool, "b", 2, std::move(l2), true));
      v.push_back(var(TypeKind::Int, "i", lit(1)));
      v.push_back(var(TypeKind::Bool, "t", arr("b", bin("-", id("i"), lit(1)))));   // b[i-1] has type bool
      v.push_back(var(TypeKind::Int, "x", bin("+", arr("a", id("i")), lit(1))));
      runBlock(a, std::move(v)); CHECK(a.errors().empty()); }

    { SemanticAnalyzer a; std::vector<StmtPtr> v;
      v.push_back(arrDecl(TypeKind::Int, "a", 3));
      v.push_back(assign(arr("a", lit(0)), blit(true)));                 // int element assigned a bool
      v.push_back(var(TypeKind::Int, "s", lit(1)));
      v.push_back(assign(arr("s", lit(0)), lit(1)));                     // s is not an array
      v.push_back(arrDecl(TypeKind::Int, "z", 0));                       // array of size zero
      v.push_back(var(TypeKind::Int, "q", arr("a", arr("a", lit(0)))));  // nested index: valid
      runBlock(a, std::move(v));
      CHECK(hasError(a, "cannot assign 'bool' to 'int'")); CHECK(hasError(a, "'s' is not an array"));
      CHECK(hasError(a, "must be greater than zero")); CHECK(a.errors().size() == 3); }

    { SemanticAnalyzer a; std::vector<StmtPtr> v;     // list for a scalar, scalar value for an array
      std::vector<ExprPtr> l; l.push_back(lit(1));
      auto sc = var(TypeKind::Int, "s"); static_cast<VarDecl&>(*sc).hasInitList = true;
      static_cast<VarDecl&>(*sc).initList = std::move(l);
      v.push_back(std::move(sc));
      auto ar = arrDecl(TypeKind::Int, "a", 2); static_cast<VarDecl&>(*ar).init = lit(5);
      v.push_back(std::move(ar));
      runBlock(a, std::move(v));
      CHECK(hasError(a, "initializer list for non-array")); CHECK(hasError(a, "cannot be initialized with a scalar")); }

    // Day 9: calls and return 
    { SemanticAnalyzer a; Program p;                  // f(int a): f(true) wrong parameter type, f(1,2) wrong count, f(1) OK
      p.decls.push_back(fn(TypeKind::Int, "f", {{TypeKind::Int, "a"}}, {}));
      std::vector<StmtPtr> body;
      std::vector<ExprPtr> a1; a1.push_back(blit(true));
      body.push_back(var(TypeKind::Int, "r1", call("f", std::move(a1))));
      std::vector<ExprPtr> a2; a2.push_back(lit(1)); a2.push_back(lit(2));
      body.push_back(var(TypeKind::Int, "r2", call("f", std::move(a2))));
      std::vector<ExprPtr> a3; a3.push_back(lit(1));
      body.push_back(var(TypeKind::Int, "r3", call("f", std::move(a3))));
      p.decls.push_back(fn(TypeKind::Void, "g", {}, std::move(body)));
      CHECK(!a.analyze(p)); CHECK(a.errors().size() == 2);
      CHECK(hasError(a, "argument 1 of call to 'f': cannot pass 'bool' as 'int'"));
      CHECK(hasError(a, "expects 1 argument(s), got 2")); }

    { SemanticAnalyzer a; Program p;                  // valid call with several arguments + using a void result
      p.decls.push_back(fn(TypeKind::Int, "add", {{TypeKind::Int, "x"}, {TypeKind::Bool, "b"}}, {}));
      p.decls.push_back(fn(TypeKind::Void, "nothing", {}, {}));
      std::vector<StmtPtr> body;
      std::vector<ExprPtr> ok; ok.push_back(lit(1)); ok.push_back(blit(true));
      body.push_back(var(TypeKind::Int, "r", call("add", std::move(ok))));
      body.push_back(var(TypeKind::Int, "bad", call("nothing")));        // void assigned to int
      body.push_back(prn(call("nothing")));
      p.decls.push_back(fn(TypeKind::Void, "g", {}, std::move(body)));
      CHECK(!a.analyze(p)); CHECK(a.errors().size() == 2);
      CHECK(hasError(a, "cannot assign 'void' to 'int'")); CHECK(hasError(a, "cannot print a value of type 'void'")); }

    { SemanticAnalyzer a; Program p;                  // return: void with a value, int without a value, wrong type, valid cases
      std::vector<StmtPtr> b1; b1.push_back(ret(lit(1)));
      p.decls.push_back(fn(TypeKind::Void, "v1", {}, std::move(b1)));
      std::vector<StmtPtr> b2; b2.push_back(ret());
      p.decls.push_back(fn(TypeKind::Int, "i1", {}, std::move(b2)));
      std::vector<StmtPtr> b3; b3.push_back(ret(blit(true)));
      p.decls.push_back(fn(TypeKind::Int, "i2", {}, std::move(b3)));
      std::vector<StmtPtr> b4; b4.push_back(ret(lit(1)));
      p.decls.push_back(fn(TypeKind::Int, "ok1", {}, std::move(b4)));
      std::vector<StmtPtr> b5; b5.push_back(ret());
      p.decls.push_back(fn(TypeKind::Void, "ok2", {}, std::move(b5)));
      CHECK(!a.analyze(p)); CHECK(a.errors().size() == 3);
      CHECK(hasError(a, "void function 'v1' should not return a value"));
      CHECK(hasError(a, "function 'i1' must return a value of type 'int'"));
      CHECK(hasError(a, "cannot return 'bool' from function 'i2' returning 'int'")); }

    { SemanticAnalyzer a; Program p;                  // return inside if/for, and a string literal
      std::vector<StmtPtr> body;
      body.push_back(prn(strLit("\"hi\"")));
      body.push_back(var(TypeKind::Int, "s", strLit("\"x\"")));
      std::vector<StmtPtr> in; in.push_back(ret(lit(0)));
      body.push_back(forS(nullptr, nullptr, nullptr, blk(std::move(in))));
      p.decls.push_back(fn(TypeKind::Int, "f", {}, std::move(body)));
      CHECK(!a.analyze(p)); CHECK(a.errors().size() == 1); CHECK(hasError(a, "cannot assign 'string' to 'int'")); }

    // Initial values in the symbol table
    { SemanticAnalyzer a; Program p;
      p.decls.push_back(var(TypeKind::Int, "g", bin("+", lit(2), bin("*", lit(3), lit(4)))));   // 14
      p.decls.push_back(var(TypeKind::Bool, "b", bin(">", lit(2), lit(3))));                    // false
      p.decls.push_back(cnst(TypeKind::Int, "N", un(UnaryOp::Neg, lit(5))));                    // -5
      p.decls.push_back(var(TypeKind::Int, "u"));                                               // no initial value
      std::vector<ExprPtr> l; l.push_back(lit(7)); l.push_back(lit(8));
      p.decls.push_back(arrDecl(TypeKind::Int, "arr", 3, std::move(l), true));
      CHECK(a.analyze(p));
      auto* g = a.symbols().lookup("g");
      CHECK(g->hasInit && g->initExpr == static_cast<VarDecl*>(p.decls[0].get())->init.get());
      CHECK(g->constValue && *g->constValue == 14);
      CHECK(a.symbols().lookup("b")->constValue && *a.symbols().lookup("b")->constValue == 0);
      CHECK(a.symbols().lookup("N")->constValue && *a.symbols().lookup("N")->constValue == -5);
      auto* u = a.symbols().lookup("u");
      CHECK(!u->hasInit && u->initExpr == nullptr && !u->constValue);
      auto* ar = a.symbols().lookup("arr");
      CHECK(ar->initList.size() == 2 && ar->initExpr == nullptr && !ar->constValue); }

    { SemanticAnalyzer a; std::vector<StmtPtr> v;     // local non-constant initial value: initExpr is set, constValue is not;
      v.push_back(var(TypeKind::Int, "x", lit(1)));   // the symbol is still reachable through all() after the block ends
      v.push_back(var(TypeKind::Int, "y", bin("+", id("x"), lit(1))));
      v.push_back(var(TypeKind::Int, "z", bin("/", lit(1), lit(0))));
      runBlock(a, std::move(v));
      const Symbol *x = nullptr, *y = nullptr, *z = nullptr;
      for (auto& s : a.symbols().all()) { if (s.name == "x") x = &s; if (s.name == "y") y = &s; if (s.name == "z") z = &s; }
      CHECK(x && x->constValue && *x->constValue == 1);
      CHECK(y && y->initExpr && !y->constValue);
      CHECK(z && z->initExpr && !z->constValue); }

    //String literal only inside print 
    { SemanticAnalyzer a; std::vector<StmtPtr> v;     // "hello";  -> error ; print("hello"); -> OK
      v.push_back(exprS(strLit("\"hello\"")));
      v.push_back(prn(strLit("\"hello\"")));
      runBlock(a, std::move(v));
      CHECK(a.errors().size() == 1); CHECK(hasError(a, "only allowed directly in 'print'")); }

    // evalConst: no overflow, no value when out of int range :
    { SemanticAnalyzer a; Program p;
      p.decls.push_back(var(TypeKind::Int, "big",       // 2147483647 * 2147483647 * 3  (overflowed long long before)
          bin("*", bin("*", lit(2147483647), lit(2147483647)), lit(3))));
      p.decls.push_back(var(TypeKind::Int, "o1", bin("+", lit(2147483647), lit(1))));          // 2^31: out of range
      p.decls.push_back(var(TypeKind::Int, "o2", bin("*", lit(2147483647), lit(2147483647)))); // out of range
      p.decls.push_back(var(TypeKind::Int, "ok1", bin("-", lit(2147483647), lit(1))));         // 2147483646
      p.decls.push_back(var(TypeKind::Int, "ok2", bin("-", un(UnaryOp::Neg, lit(2147483647)), lit(1))));  // -2147483648 fits
      p.decls.push_back(var(TypeKind::Int, "o3", un(UnaryOp::Neg, bin("-", un(UnaryOp::Neg, lit(2147483647)), lit(1)))));  // 2^31
      p.decls.push_back(var(TypeKind::Int, "o4", bin("/", bin("-", un(UnaryOp::Neg, lit(2147483647)), lit(1)), un(UnaryOp::Neg, lit(1)))));  // INT_MIN / -1
      p.decls.push_back(var(TypeKind::Int, "dz", bin("/", lit(1), lit(0))));
      p.decls.push_back(var(TypeKind::Bool, "cmp", bin(">", bin("*", lit(46341), lit(46341)), lit(0))));   // 2147488281 out of range -> no value
      CHECK(a.analyze(p));                              // overflow in a constant initializer is not a semantic error
      for (const char* n : {"big", "o1", "o2", "o3", "o4", "dz", "cmp"}) {
          auto* s = a.symbols().lookup(n);
          CHECK(s && s->initExpr && !s->constValue);    // expression kept, value not computed
      }
      CHECK(a.symbols().lookup("ok1")->constValue && *a.symbols().lookup("ok1")->constValue == 2147483646);
      CHECK(a.symbols().lookup("ok2")->constValue && *a.symbols().lookup("ok2")->constValue == -2147483647LL - 1); }

    // Used before declaration, redefinition return, constant array index :
    { SemanticAnalyzer a; std::vector<StmtPtr> v;     // x = 10; int x;   -> "used before declaration"
      v.push_back(assign(id("x"), lit(10)));
      v.push_back(var(TypeKind::Int, "x"));
      runBlock(a, std::move(v));
      CHECK(a.errors().size() == 1); CHECK(hasError(a, "variable 'x' used before declaration")); }

    { SemanticAnalyzer a; std::vector<StmtPtr> v;     // a name that is NEVER declared stays "undeclared"
      v.push_back(assign(id("never"), lit(1)));
      v.push_back(var(TypeKind::Int, "x"));
      runBlock(a, std::move(v));
      CHECK(a.errors().size() == 1); CHECK(hasError(a, "use of undeclared identifier 'never'")); }

    { SemanticAnalyzer a; std::vector<StmtPtr> inner;  // { int x; }  x = 1;   -> x is gone after the block: "undeclared"
      inner.push_back(var(TypeKind::Int, "x"));
      std::vector<StmtPtr> v;
      v.push_back(blk(std::move(inner)));
      v.push_back(assign(id("x"), lit(1)));
      runBlock(a, std::move(v));
      CHECK(a.errors().size() == 1); CHECK(hasError(a, "undeclared identifier 'x'")); }

    { SemanticAnalyzer a; std::vector<StmtPtr> v;     // use inside a nested block of a name declared LATER in the outer block
      std::vector<StmtPtr> inner; inner.push_back(assign(id("y"), lit(1)));
      v.push_back(blk(std::move(inner)));
      v.push_back(var(TypeKind::Int, "y"));
      runBlock(a, std::move(v));
      CHECK(hasError(a, "variable 'y' used before declaration")); }

    { SemanticAnalyzer a; Program p;                  // main calls f, but f is defined AFTER main
      std::vector<StmtPtr> body; body.push_back(exprS(call("f")));
      p.decls.push_back(fn(TypeKind::Void, "main", {}, std::move(body)));
      p.decls.push_back(fn(TypeKind::Void, "f", {}, {}));
      CHECK(!a.analyze(p)); CHECK(a.errors().size() == 1);
      CHECK(hasError(a, "function 'f' used before declaration")); }

    { SemanticAnalyzer a; Program p;                  // a call to a function that never exists stays "undeclared function"
      std::vector<StmtPtr> body; body.push_back(exprS(call("nope")));
      p.decls.push_back(fn(TypeKind::Void, "main", {}, std::move(body)));
      CHECK(!a.analyze(p)); CHECK(hasError(a, "call to undeclared function 'nope'")); }

    { SemanticAnalyzer a; Program p;                  // a function uses a global that is declared after it
      std::vector<StmtPtr> body; body.push_back(assign(id("g"), lit(1)));
      p.decls.push_back(fn(TypeKind::Void, "f", {}, std::move(body)));
      p.decls.push_back(var(TypeKind::Int, "g"));
      CHECK(!a.analyze(p)); CHECK(hasError(a, "variable 'g' used before declaration")); }

    { SemanticAnalyzer a; Program p;                  // function defined twice, with a return inside: only the redefinition error
      std::vector<StmtPtr> b1; b1.push_back(ret(lit(1)));
      p.decls.push_back(fn(TypeKind::Int, "f", {}, std::move(b1)));
      std::vector<StmtPtr> b2; b2.push_back(ret(lit(2)));
      p.decls.push_back(fn(TypeKind::Int, "f", {}, std::move(b2)));
      CHECK(!a.analyze(p)); CHECK(a.errors().size() == 1);
      CHECK(hasError(a, "redefinition of 'f'")); CHECK(!hasError(a, "outside of a function")); }

    { SemanticAnalyzer a; Program p;                  // the redefinition's own return type is still checked
      std::vector<StmtPtr> b1; b1.push_back(ret(lit(1)));
      p.decls.push_back(fn(TypeKind::Int, "f", {}, std::move(b1)));
      std::vector<StmtPtr> b2; b2.push_back(ret(blit(true)));
      p.decls.push_back(fn(TypeKind::Int, "f", {}, std::move(b2)));
      a.analyze(p);
      CHECK(a.errors().size() == 2); CHECK(hasError(a, "cannot return 'bool' from function 'f' returning 'int'")); }

    { SemanticAnalyzer a; std::vector<StmtPtr> v;     // constant array index out of bounds: a[3] and a[-1] and a[1+2] for size 3
      v.push_back(arrDecl(TypeKind::Int, "a", 3));
      v.push_back(assign(arr("a", lit(3)), lit(1)));
      v.push_back(assign(arr("a", un(UnaryOp::Neg, lit(1))), lit(2)));
      v.push_back(assign(arr("a", bin("+", lit(1), lit(2))), lit(3)));
      v.push_back(assign(arr("a", lit(0)), lit(4)));                 // valid
      v.push_back(assign(arr("a", lit(2)), lit(5)));                 // valid (last element)
      v.push_back(var(TypeKind::Int, "i", lit(7)));
      v.push_back(assign(arr("a", id("i")), lit(6)));                // not constant: not checked
      runBlock(a, std::move(v));
      CHECK(a.errors().size() == 3);
      CHECK(hasError(a, "array index 3 is out of bounds for array 'a' of size 3"));
      CHECK(hasError(a, "array index -1 is out of bounds"));
      CHECK(a.errors()[2].message.find("array index 3") != std::string::npos); }

    { SemanticAnalyzer a; std::vector<StmtPtr> v;     // an array of size 0 gives only the size error, not an extra bounds error
      v.push_back(arrDecl(TypeKind::Int, "z", 0));
      v.push_back(assign(arr("z", lit(0)), lit(1)));
      runBlock(a, std::move(v));
      CHECK(a.errors().size() == 1); CHECK(hasError(a, "must be greater than zero")); }

    std::printf(failed ? "%d FAILED\n" : "all semantic tests passed\n", failed);
    return failed != 0;
}