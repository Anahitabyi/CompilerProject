// MiniC AST tests (no framework). Three groups:
//   1. tree shape and node fields produced by the parser (kinds, fields, positions)
//   2. annotation written by semantic analysis (annotatedType, symbol links)
//   3. exact text of the annotated dump

// Build & run from the repository root:
//   g++ -std=c++17 -Iinclude src/scanner.cpp src/parser.cpp src/ast_dump.cpp src/semantic.cpp src/symbol.cpp tests/ast_tests.cpp -o ast_tests  ./ast_tests

#include <iostream>
#include <string>

#include "minic/parser.hpp"
#include "minic/semantic.hpp"

using namespace minic;

namespace {

int passed = 0, failed = 0;
std::string current;
bool currentOk = true;

void begin(const std::string& name) { current = name; currentOk = true; }
void end() {
    if (currentOk) { ++passed; std::cout << "ok    " << current << "\n"; }
}
void check(bool cond, const std::string& what) {
    if (cond) return;
    if (currentOk) { ++failed; std::cout << "FAIL  " << current << "\n"; }
    currentOk = false;
    std::cout << "      " << what << "\n";
}

struct Unit {
    ParseResult r;
    SemanticAnalyzer sa;
    explicit Unit(const std::string& src, bool analyze) {
        r = parse(scan(src));
        if (!r.errors.empty())
            check(false, "unexpected syntax error: " + r.errors[0].message);
        else if (analyze)
            sa.analyze(*r.ast);
    }
    Program& prog() { return *r.ast; }
};

std::string M(const std::string& body) { return "int main() {\n" + body + "\n}\n"; }

std::vector<StmtPtr>& body(Unit& u) {
    return static_cast<FunctionDecl&>(*u.prog().decls.back()).body->stmts;
}
template <class T, class N> T& as(N& n) { return static_cast<T&>(n); }
bool isKind(const Node* n, NodeKind k) { return n && n->kind == k; }
std::string pos(const Node& n) { return std::to_string(n.line) + ":" + std::to_string(n.column); }

void dumpIs(const std::string& name, const std::string& src, bool analyze, const std::string& expected) {
    begin(name);
    Unit u(src, analyze);
    std::string got = dump(u.prog());
    check(got == expected, "expected " + expected + "\n      got      " + got);
    end();
}

}

int main() {
    std::cout << "== 1. tree shape and fields ==\n";

    {   begin("VarDecl scalar: fields and position");
        Unit u("int x = 2;", false);
        auto& d = as<VarDecl>(*u.prog().decls[0]);
        check(d.kind == NodeKind::VarDecl && d.type == TypeKind::Int && d.name == "x", "kind/type/name");
        check(!d.isArray && !d.hasInitList, "not an array");
        check(isKind(d.init.get(), NodeKind::Literal) && as<Literal>(*d.init).text == "2", "init literal 2");
        check(pos(d) == "1:1", "position is the type token, got " + pos(d));
        end(); }

    {   begin("VarDecl array with init list");
        Unit u("bool f[3] = {true, false, true};", false);
        auto& d = as<VarDecl>(*u.prog().decls[0]);
        check(d.type == TypeKind::Bool && d.isArray && d.arraySize == 3, "bool array of 3");
        check(d.hasInitList && d.init == nullptr && d.initList.size() == 3, "list of 3, init null");
        check(as<Literal>(*d.initList[1]).litKind == Literal::Kind::Bool, "elements are bool literals");
        end(); }

    {   begin("VarDecl without init");
        Unit u("int a[4]; int y;", false);
        auto& a = as<VarDecl>(*u.prog().decls[0]);
        auto& y = as<VarDecl>(*u.prog().decls[1]);
        check(a.isArray && a.arraySize == 4 && !a.hasInitList && !a.init, "array without init");
        check(!y.isArray && !y.init, "scalar without init");
        end(); }

    {   begin("ConstDecl: init always set, position is 'final'");
        Unit u("  final int K = 10;", false);
        auto& c = as<ConstDecl>(*u.prog().decls[0]);
        check(c.kind == NodeKind::ConstDecl && c.name == "K" && c.type == TypeKind::Int, "fields");
        check(c.init != nullptr, "init set");
        check(pos(c) == "1:3", "position of 'final', got " + pos(c));
        end(); }

    {   begin("FunctionDecl and Param");
        Unit u("void f(int a, bool b) { }", false);
        auto& f = as<FunctionDecl>(*u.prog().decls[0]);
        check(f.returnType == TypeKind::Void && f.name == "f", "return type and name");
        check(f.params.size() == 2, "two params");
        check(f.params[0]->type == TypeKind::Int && f.params[0]->name == "a", "param a");
        check(f.params[1]->type == TypeKind::Bool && f.params[1]->name == "b", "param b");
        check(pos(*f.params[1]) == "1:15", "param position is its type token, got " + pos(*f.params[1]));
        check(f.body && f.body->stmts.empty(), "empty body");
        end(); }

    {   begin("Program keeps file order and kinds");
        Unit u("int a; final int b = 1; void f() {} bool c;", false);
        auto& d = u.prog().decls;
        check(d.size() == 4, "4 declarations");
        check(d[0]->kind == NodeKind::VarDecl && d[1]->kind == NodeKind::ConstDecl &&
              d[2]->kind == NodeKind::FunctionDecl && d[3]->kind == NodeKind::VarDecl, "kinds in order");
        end(); }

    {   begin("precedence: 2 + 3 * 4");
        Unit u(M("int x = 2 + 3 * 4;"), false);
        auto& e = as<BinaryExpr>(*as<VarDecl>(*body(u)[0]).init);
        check(e.op == "+", "root is +");
        check(as<Literal>(*e.left).text == "2", "left is 2");
        check(isKind(e.right.get(), NodeKind::BinaryExpr) && as<BinaryExpr>(*e.right).op == "*", "right is *");
        check(pos(e) == "2:11", "BinaryExpr position is the operator, got " + pos(e));
        end(); }

    {   begin("parentheses leave no node");
        Unit u(M("int x = (1 + 2) * 3;"), false);
        auto& e = as<BinaryExpr>(*as<VarDecl>(*body(u)[0]).init);
        check(e.op == "*" && isKind(e.left.get(), NodeKind::BinaryExpr) && as<BinaryExpr>(*e.left).op == "+",
              "(+) is a direct child of *");
        end(); }

    {   begin("left associativity: 8 - 3 - 2");
        Unit u(M("int x = 8 - 3 - 2;"), false);
        auto& e = as<BinaryExpr>(*as<VarDecl>(*body(u)[0]).init);
        check(e.op == "-" && isKind(e.left.get(), NodeKind::BinaryExpr), "root - with - on the left");
        check(as<Literal>(*e.right).text == "2", "right is 2");
        end(); }

    {   begin("logical and relational structure");
        Unit u(M("bool r = a < b and c == d or not e;"), false);
        auto& e = as<BinaryExpr>(*as<VarDecl>(*body(u)[0]).init);
        check(e.op == "or" && as<BinaryExpr>(*e.left).op == "and", "or(and(..), ..)");
        check(isKind(e.right.get(), NodeKind::UnaryExpr) && as<UnaryExpr>(*e.right).op == UnaryOp::Not, "right is not");
        end(); }

    {   begin("unary operators");
        Unit u(M("int a = -x; bool b = not y; ++i; i--;"), false);
        auto& s = body(u);
        check(as<UnaryExpr>(*as<VarDecl>(*s[0]).init).op == UnaryOp::Neg, "Neg");
        check(as<UnaryExpr>(*as<VarDecl>(*s[1]).init).op == UnaryOp::Not, "Not");
        check(as<UnaryExpr>(*as<ExprStmt>(*s[2]).expr).op == UnaryOp::PreInc, "PreInc");
        auto& post = as<UnaryExpr>(*as<ExprStmt>(*s[3]).expr);
        check(post.op == UnaryOp::PostDec, "PostDec");
        check(pos(post) == "2:35", "postfix position is the ++/-- token, got " + pos(post));
        end(); }

    {   begin("literals: int, bool, string (quotes kept)");
        Unit u(M("print 7; print true; print \"hi\";"), false);
        auto& s = body(u);
        auto& i = as<Literal>(*as<PrintStmt>(*s[0]).expr);
        auto& b = as<Literal>(*as<PrintStmt>(*s[1]).expr);
        auto& t = as<Literal>(*as<PrintStmt>(*s[2]).expr);
        check(i.litKind == Literal::Kind::Int && i.text == "7", "int");
        check(b.litKind == Literal::Kind::Bool && b.text == "true", "bool");
        check(t.litKind == Literal::Kind::String && t.text == "\"hi\"", "string text keeps quotes: " + t.text);
        end(); }

    {   begin("AssignStmt targets: Identifier and ArrayAccess");
        Unit u(M("x = 1; a[i + 1] = 2;"), false);
        auto& s = body(u);
        auto& a1 = as<AssignStmt>(*s[0]);
        auto& a2 = as<AssignStmt>(*s[1]);
        check(isKind(a1.target.get(), NodeKind::Identifier) && as<Identifier>(*a1.target).name == "x", "x");
        check(isKind(a2.target.get(), NodeKind::ArrayAccess), "a[...]");
        auto& acc = as<ArrayAccess>(*a2.target);
        check(acc.name == "a" && isKind(acc.index.get(), NodeKind::BinaryExpr), "name and index expr");
        check(pos(a1) == "2:1", "AssignStmt position is its first token, got " + pos(a1));
        end(); }

    {   begin("CallExpr: name, args, nesting, position");
        Unit u(M("f(1, g(2), x);"), false);
        auto& c = as<CallExpr>(*as<ExprStmt>(*body(u)[0]).expr);
        check(c.name == "f" && c.args.size() == 3, "f with 3 args");
        check(isKind(c.args[1].get(), NodeKind::CallExpr) && as<CallExpr>(*c.args[1]).name == "g", "nested call g");
        check(pos(c) == "2:1", "position is the name token, got " + pos(c));
        end(); }

    {   begin("IfStmt: bodies are not wrapped in Block");
        Unit u(M("if (a) x = 1; else x = 2;"), false);
        auto& i = as<IfStmt>(*body(u)[0]);
        check(isKind(i.thenBranch.get(), NodeKind::AssignStmt), "then is AssignStmt");
        check(isKind(i.elseBranch.get(), NodeKind::AssignStmt), "else is AssignStmt");
        end(); }

    {   begin("else if is an IfStmt in elseBranch");
        Unit u(M("if (a) x = 1; else if (b) x = 2; else x = 3;"), false);
        auto& i = as<IfStmt>(*body(u)[0]);
        check(isKind(i.elseBranch.get(), NodeKind::IfStmt), "else holds an IfStmt");
        check(as<IfStmt>(*i.elseBranch).elseBranch != nullptr, "inner has its own else");
        end(); }

    {   begin("dangling else binds to the nearest if");
        Unit u(M("if (a) if (b) x = 1; else x = 2;"), false);
        auto& outer = as<IfStmt>(*body(u)[0]);
        check(outer.elseBranch == nullptr, "outer if has no else");
        auto& inner = as<IfStmt>(*outer.thenBranch);
        check(inner.elseBranch != nullptr, "inner if has the else");
        end(); }

    {   begin("WhileStmt with single-statement body");
        Unit u(M("while (i < 3) i++;"), false);
        auto& w = as<WhileStmt>(*body(u)[0]);
        check(isKind(w.body.get(), NodeKind::ExprStmt), "body is ExprStmt (no Block)");
        end(); }

    {   begin("ForStmt with declaration, condition and step");
        Unit u(M("for (int i = 0; i < 3; i++) print i;"), false);
        auto& f = as<ForStmt>(*body(u)[0]);
        check(isKind(f.init.get(), NodeKind::VarDecl) && !as<VarDecl>(*f.init).isArray, "init is scalar VarDecl");
        check(isKind(f.cond.get(), NodeKind::BinaryExpr), "cond");
        check(isKind(f.post.get(), NodeKind::ExprStmt) &&
              as<UnaryExpr>(*as<ExprStmt>(*f.post).expr).op == UnaryOp::PostInc, "post is ExprStmt(PostInc)");
        check(isKind(f.body.get(), NodeKind::PrintStmt), "body is PrintStmt");
        end(); }

    {   begin("ForStmt with all parts empty");
        Unit u(M("for (;;) { break; }"), false);
        auto& f = as<ForStmt>(*body(u)[0]);
        check(!f.init && !f.cond && !f.post, "init, cond, post are null");
        check(isKind(f.body.get(), NodeKind::Block), "body is Block");
        end(); }

    {   begin("ForStmt with assignment init and assignment step");
        Unit u(M("for (i = 0; ; i = i + 1) {}"), false);
        auto& f = as<ForStmt>(*body(u)[0]);
        check(isKind(f.init.get(), NodeKind::AssignStmt), "init AssignStmt");
        check(!f.cond, "cond null");
        check(isKind(f.post.get(), NodeKind::AssignStmt), "post AssignStmt");
        end(); }

    {   begin("Return / Print / Break / Continue");
        Unit u(M("return; return 1; print 2; break; continue;"), false);
        auto& s = body(u);
        check(as<ReturnStmt>(*s[0]).value == nullptr, "return; has null value");
        check(as<ReturnStmt>(*s[1]).value != nullptr, "return 1; has value");
        check(isKind(s[2].get(), NodeKind::PrintStmt), "PrintStmt");
        check(isKind(s[3].get(), NodeKind::BreakStmt), "BreakStmt");
        check(isKind(s[4].get(), NodeKind::ContinueStmt), "ContinueStmt");
        end(); }

    {   begin("Block nesting");
        Unit u(M("{ { } }"), false);
        auto& outer = as<Block>(*body(u)[0]);
        check(outer.stmts.size() == 1 && isKind(outer.stmts[0].get(), NodeKind::Block), "Block inside Block");
        end(); }

    {   begin("no annotation before semantic analysis");
        Unit u(M("int x = 1; x = x + 2;"), false);
        auto& init = *as<VarDecl>(*body(u)[0]).init;
        auto& id = *as<AssignStmt>(*body(u)[1]).target;
        check(init.annotatedType.empty() && id.annotatedType.empty(), "annotatedType empty");
        check(id.symbol == nullptr, "symbol null");
        end(); }

    std::cout << "\n== 2. annotation from semantic analysis ==\n";

    {   begin("expression types");
        Unit u(M("int a = 1 + 2; bool b = 1 < 2; bool c = b and not b; int d = -a; print \"s\";"), true);
        auto& s = body(u);
        check(as<VarDecl>(*s[0]).init->annotatedType == "int", "1 + 2 : int");
        check(as<VarDecl>(*s[1]).init->annotatedType == "bool", "1 < 2 : bool");
        auto& andE = *as<VarDecl>(*s[2]).init;
        check(andE.annotatedType == "bool", "b and not b : bool");
        check(as<BinaryExpr>(andE).right->annotatedType == "bool", "not b : bool");
        check(as<VarDecl>(*s[3]).init->annotatedType == "int", "-a : int");
        check(as<PrintStmt>(*s[4]).expr->annotatedType == "string", "\"s\" : string");
        end(); }

    {   begin("every sub-expression is annotated");
        Unit u(M("int a = 1; int r = (a + 2) * f2(a);"), true);
        auto& mul = as<BinaryExpr>(*as<VarDecl>(*body(u)[1]).init);
        check(!mul.annotatedType.empty() && !mul.left->annotatedType.empty() &&
              !mul.right->annotatedType.empty(), "root, left and right have a type");
        end(); }

    {   begin("type error gives 'error' and keeps analysing");
        Unit u(M("int x = 1 + true; int y = x;"), true);
        check(u.sa.errors().size() == 1, "exactly one semantic error");
        check(as<VarDecl>(*body(u)[0]).init->annotatedType == "error", "1 + true : error");
        check(as<VarDecl>(*body(u)[1]).init->annotatedType == "int", "later statements still typed");
        end(); }

    {   begin("Identifier links to its declaration");
        Unit u(M("int x = 5;\n    print x;"), true);
        auto& id = as<Identifier>(*as<PrintStmt>(*body(u)[1]).expr);
        auto* s = static_cast<const Symbol*>(id.symbol);
        check(s != nullptr, "symbol set");
        if (s) {
            check(s->name == "x" && s->type == "int" && s->kind == SymbolKind::Variable, "name/type/kind");
            check(s->line == 2 && s->column == 1, "declared at 2:1, got " + std::to_string(s->line) + ":" + std::to_string(s->column));
            check(s->scopeLevel == 1, "scope level 1 (function body)");
        }
        end(); }

    {   begin("two uses of one variable share one Symbol");
        Unit u(M("int x = 1; x = x + 1;"), true);
        auto& as1 = as<AssignStmt>(*body(u)[1]);
        const void* s1 = as1.target->symbol;
        const void* s2 = as<BinaryExpr>(*as1.value).left->symbol;
        check(s1 != nullptr && s1 == s2, "same pointer");
        end(); }

    {   begin("parameter, constant and function symbols");
        Unit u("int f(int n) { final int K = 2; return n + K; }\n"
               "int main() { return f(1); }", true);
        auto& f = as<FunctionDecl>(*u.prog().decls[0]);
        auto& ret = as<ReturnStmt>(*f.body->stmts[1]);
        auto& add = as<BinaryExpr>(*ret.value);
        auto* n = static_cast<const Symbol*>(add.left->symbol);
        auto* k = static_cast<const Symbol*>(add.right->symbol);
        check(n && n->kind == SymbolKind::Parameter && n->type == "int", "n is a Parameter");
        check(k && k->kind == SymbolKind::Constant && k->isFinal(), "K is a Constant");
        auto& m = as<FunctionDecl>(*u.prog().decls[1]);
        auto& call = as<CallExpr>(*as<ReturnStmt>(*m.body->stmts[0]).value);
        auto* fs = static_cast<const Symbol*>(call.symbol);
        check(fs && fs->isFunction() && fs->type == "int", "call links to function f : int");
        check(fs && fs->paramTypes.size() == 1 && fs->paramTypes[0] == "int", "paramTypes {int}");
        check(fs && fs->scopeLevel == 0, "function is global");
        check(call.annotatedType == "int", "call has the return type");
        end(); }

    {   begin("ArrayAccess links to the array symbol");
        Unit u(M("int a[3] = {1, 2, 3}; int v = a[1];"), true);
        auto& acc = as<ArrayAccess>(*as<VarDecl>(*body(u)[1]).init);
        auto* s = static_cast<const Symbol*>(acc.symbol);
        check(s && s->isArray && s->arraySize == 3 && s->type == "int", "array symbol int[3]");
        check(acc.annotatedType == "int" && acc.index->annotatedType == "int", "element and index types");
        end(); }

    {   begin("shadowing: inner and outer x are different symbols");
        Unit u(M("int x = 1; { bool x = true; print x; } print x;"), true);
        auto& s = body(u);
        auto& inner = as<Identifier>(*as<PrintStmt>(*as<Block>(*s[1]).stmts[1]).expr);
        auto& outer = as<Identifier>(*as<PrintStmt>(*s[2]).expr);
        auto* si = static_cast<const Symbol*>(inner.symbol);
        auto* so = static_cast<const Symbol*>(outer.symbol);
        check(si && so && si != so, "different symbols");
        check(inner.annotatedType == "bool" && outer.annotatedType == "int", "bool inside, int outside");
        check(si && so && si->scopeLevel == so->scopeLevel + 1, "inner scope is one deeper");
        end(); }

    {   begin("for-header variable is local to the loop");
        Unit u(M("for (int i = 0; i < 2; i++) { } print i;"), true);
        check(u.sa.errors().size() == 1 && u.sa.errors()[0].message.find("undeclared") != std::string::npos,
              "i after the loop is an undeclared identifier");
        end(); }

    {   begin("undeclared name: no symbol, type 'error'");
        Unit u(M("print y;"), true);
        auto& id = *as<PrintStmt>(*body(u)[0]).expr;
        check(id.symbol == nullptr && id.annotatedType == "error", "symbol null, type error");
        end(); }

    std::cout << "\n== 3. exact annotated dump ==\n";

    dumpIs("dump without analysis has no labels", "int x = 2;", false, "(Program (VarDecl int x 2))");
    dumpIs("dump after analysis: simple declaration", "int x = 2;", true, "(Program (VarDecl int x 2:int))");
    dumpIs("a + b * 2 (types on every node)", M("int a = 1; int b = 2; int c = a + b * 2;"), true,
           "(Program (Func int main (params) (Block (VarDecl int a 1:int) (VarDecl int b 2:int) "
           "(VarDecl int c (+ a:int@2:1 (* b:int@2:12 2:int):int):int))))");
    dumpIs("a < b : bool", M("int a = 1; int b = 2; bool r = a < b;"), true,
           "(Program (Func int main (params) (Block (VarDecl int a 1:int) (VarDecl int b 2:int) "
           "(VarDecl bool r (< a:int@2:1 b:int@2:12):bool))))");
    dumpIs("recursive factorial", "int fact(int n) {\n    if (n <= 1) { return 1; }\n    return n * fact(n - 1);\n}", true,
           "(Program (Func int fact (params (int n)) (Block (If (<= n:int@1:10 1:int):bool (Block (Return 1:int))) "
           "(Return (* n:int@1:10 (Call fact@1:1 (- n:int@1:10 1:int):int):int):int))))");
    dumpIs("shadowing shows both definitions",
           "int main() {\n    int x = 10;\n    {\n        bool x = true;\n        print x;\n    }\n    print x;\n    return 0;\n}",
           true,
           "(Program (Func int main (params) (Block (VarDecl int x 10:int) "
           "(Block (VarDecl bool x true:bool) (Print x:bool@4:9)) (Print x:int@2:5) (Return 0:int))))");
    dumpIs("array access and call carry definition positions",
           "int f(int n) { return n; }\nint main() {\n    int a[2] = {1, 2};\n    return f(a[0]);\n}", true,
           "(Program (Func int f (params (int n)) (Block (Return n:int@1:7))) "
           "(Func int main (params) (Block (VarDecl int[2] a (init 1:int 2:int)) "
           "(Return (Call f@1:1 (Index a@3:5 0:int):int):int))))");
    dumpIs("for loop with underscores for empty parts", M("for (;;) { break; }"), true,
           "(Program (Func int main (params) (Block (For _ _ _ (Block (Break))))))");
    dumpIs("5++ is typed 'error' (semantic error, parser accepted it)", M("5++;"), true,
           "(Program (Func int main (params) (Block (ExprStmt (post++ 5:int):error))))");
    dumpIs("undeclared name has no @ tag", M("print y;"), true,
           "(Program (Func int main (params) (Block (Print y:error))))");
    dumpIs("string literal", M("print \"hi\";"), true,
           "(Program (Func int main (params) (Block (Print \"hi\":string))))");

    std::cout << "\n" << passed << " passed, " << failed << " failed\n";
    return failed == 0 ? 0 : 1;
}
