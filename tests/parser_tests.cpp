// MiniC parser tests (no framework). Covers: AST shape, precedence/associativity,
// dangling else, for/array/function forms, and syntax-error reporting + recovery.

// Build & run from the repository root:
//   g++ -std=c++17 -Iinclude src/scanner.cpp src/parser.cpp src/ast_dump.cpp tests/parser_tests.cpp -o parser_tests
//   ./parser_tests

#include <iostream>
#include <string>
#include <vector>

#include "minic/parser.hpp"

using namespace minic;

namespace {

int passed = 0, failed = 0;

void fail(const std::string& name, const std::string& why) {
    ++failed;
    std::cout << "FAIL  " << name << "\n      " << why << "\n";
}
void pass(const std::string& name) {
    ++passed;
    std::cout << "ok    " << name << "\n";
}

// "int main() { <body> }" and the expected dump of its single function
std::string M(const std::string& body) { return "int main() {\n" + body + "\n}\n"; }
std::string E(const std::string& stmts) {
    return "(Program (Func int main (params) " + std::string(stmts.empty() ? "(Block)" : "(Block " + stmts + ")") + "))";
}

bool run(const std::string& name, const std::string& src, ParseResult& out) {
    try {
        out = parse(scan(src));
        return true;
    } catch (const std::exception& e) {
        fail(name, std::string("scanner threw: ") + e.what());
        return false;
    }
}

// Valid program: no syntax errors and the dump matches exactly.
void ok(const std::string& name, const std::string& src, const std::string& expected) {
    ParseResult r;
    if (!run(name, src, r)) return;
    if (!r.errors.empty()) {
        fail(name, "unexpected syntax error " + std::to_string(r.errors[0].line) + ":" +
                       std::to_string(r.errors[0].column) + " " + r.errors[0].message);
        return;
    }
    std::string got = dump(*r.ast);
    if (got != expected) { fail(name, "expected " + expected + "\n      got      " + got); return; }
    pass(name);
}

struct ErrCase {
    std::string name, src;
    int count;                 // exact number of syntax errors
    int line, col;             // position of the FIRST error (col -1: not checked)
    std::string msg;           // substring of the first error's message
    std::string dumpHas;       // substring that must still be in the (partial) AST ("" = skip)
};

void err(const ErrCase& c) {
    ParseResult r;
    if (!run(c.name, c.src, r)) return;
    if (static_cast<int>(r.errors.size()) != c.count) {
        std::string all;
        for (auto& e : r.errors)
            all += "\n        " + std::to_string(e.line) + ":" + std::to_string(e.column) + " " + e.message;
        fail(c.name, "expected " + std::to_string(c.count) + " error(s), got " +
                         std::to_string(r.errors.size()) + all);
        return;
    }
    const ParseError& f = r.errors[0];
    if (f.line != c.line || (c.col >= 0 && f.column != c.col)) {
        fail(c.name, "first error at " + std::to_string(f.line) + ":" + std::to_string(f.column) +
                         ", expected " + std::to_string(c.line) + ":" + std::to_string(c.col));
        return;
    }
    if (f.message.find(c.msg) == std::string::npos) {
        fail(c.name, "message \"" + f.message + "\" does not contain \"" + c.msg + "\"");
        return;
    }
    if (!c.dumpHas.empty()) {
        std::string d = dump(*r.ast);
        if (d.find(c.dumpHas) == std::string::npos) {
            fail(c.name, "recovery lost \"" + c.dumpHas + "\"; partial AST: " + d);
            return;
        }
    }
    pass(c.name);
}

}  // namespace

int main() {
    std::cout << "== valid programs ==\n";
    ok("empty program", "", "(Program)");
    ok("global var", "int x;", "(Program (VarDecl int x))");
    ok("global var with init", "int x = 2;", "(Program (VarDecl int x 2))");
    ok("bool var", "bool b = true;", "(Program (VarDecl bool b true))");
    ok("final int", "final int x = 10;", "(Program (ConstDecl int x 10))");
    ok("final bool", "final bool b = false;", "(Program (ConstDecl bool b false))");
    ok("array decl", "int a[3];", "(Program (VarDecl int[3] a))");
    ok("array with init list", "int a[3] = {1, 2, 3};", "(Program (VarDecl int[3] a (init 1 2 3)))");
    ok("bool array", "bool f[2] = {true, false};", "(Program (VarDecl bool[2] f (init true false)))");
    ok("order of top-level decls", "int a; void f() {} int b;",
       "(Program (VarDecl int a) (Func void f (params) (Block)) (VarDecl int b))");
    ok("comments are skipped", "// c\nint x; /* multi\nline */ int y;", "(Program (VarDecl int x) (VarDecl int y))");

    ok("precedence: * over +", M("int x = 2 + 3 * 4;"), E("(VarDecl int x (+ 2 (* 3 4)))"));
    ok("left assoc of -", M("int x = 1 - 2 - 3;"), E("(VarDecl int x (- (- 1 2) 3))"));
    ok("left assoc of /", M("int x = 8 / 4 / 2;"), E("(VarDecl int x (/ (/ 8 4) 2))"));
    ok("parentheses", M("int x = (2 + 3) * 4;"), E("(VarDecl int x (* (+ 2 3) 4))"));
    ok("% same level as *", M("int x = 1 + 7 % 4 * 2;"), E("(VarDecl int x (+ 1 (* (% 7 4) 2)))"));
    ok("relational over equality", M("bool r = a < b == c > d;"), E("(VarDecl bool r (== (< a b) (> c d)))"));
    ok("and over or, not binds tight", M("bool r = a < b and c == d or not e;"),
       E("(VarDecl bool r (or (and (< a b) (== c d)) (not e)))"));
    ok("unary minus", M("int r = -x * 2;"), E("(VarDecl int r (* (neg x) 2))"));
    ok("double unary minus", M("int r = - -x;"), E("(VarDecl int r (neg (neg x)))"));
    ok("binary minus then unary", M("int r = x - -1;"), E("(VarDecl int r (- x (neg 1)))"));
    ok("not not", M("bool r = not not a;"), E("(VarDecl bool r (not (not a)))"));
    ok("array access in expr", M("int r = a[i + 1] * 2;"), E("(VarDecl int r (* (Index a (+ i 1)) 2))"));
    ok("call with args", M("f(1, g(2), x);"), E("(ExprStmt (Call f 1 (Call g 2) x))"));
    ok("call without args", M("f();"), E("(ExprStmt (Call f))"));

    ok("assignment", M("x = 1;"), E("(Assign x 1)"));
    ok("array element assignment", M("a[i + 1] = 2;"), E("(Assign (Index a (+ i 1)) 2)"));
    ok("postfix ++", M("i++;"), E("(ExprStmt (post++ i))"));
    ok("prefix --", M("--i;"), E("(ExprStmt (--pre i))"));
    ok("postfix on array element", M("a[0]++;"), E("(ExprStmt (post++ (Index a 0)))"));
    ok("prefix ++ inside an expression", M("int r = ++x + 1;"), E("(VarDecl int r (+ (++pre x) 1))"));
    ok("local decls", M("int x = 1; bool b; final int c = 2; int a[2] = {1, 2};"),
       E("(VarDecl int x 1) (VarDecl bool b) (ConstDecl int c 2) (VarDecl int[2] a (init 1 2))"));
    ok("print", M("print 1 + 2;"), E("(Print (+ 1 2))"));
    ok("print string literal", M("print \"hi\";"), E("(Print \"hi\")"));
    ok("print with a call", M("print f(1);"), E("(Print (Call f 1))"));
    ok("return with value", M("return x + 1;"), E("(Return (+ x 1))"));
    ok("return without value", M("return;"), E("(Return)"));
    ok("break and continue", M("while (true) { break; continue; }"),
       E("(While true (Block (Break) (Continue)))"));
    ok("nested blocks", M("{ { } }"), E("(Block (Block))"));

    ok("if", M("if (a) b = 1;"), E("(If a (Assign b 1))"));
    ok("if else with blocks", M("if (a) { x = 1; } else { x = 2; }"),
       E("(If a (Block (Assign x 1)) (Block (Assign x 2)))"));
    ok("else if chain", M("if (a) x = 1; else if (b) x = 2; else x = 3;"),
       E("(If a (Assign x 1) (If b (Assign x 2) (Assign x 3)))"));
    ok("dangling else binds to nearest if", M("if (a) if (b) x = 1; else x = 2;"),
       E("(If a (If b (Assign x 1) (Assign x 2)))"));
    ok("dangling else with braces on outer", M("if (a) { if (b) x = 1; } else x = 2;"),
       E("(If a (Block (If b (Assign x 1))) (Assign x 2))"));
    ok("while", M("while (i < 3) { i++; }"), E("(While (< i 3) (Block (ExprStmt (post++ i))))"));
    ok("while single statement body", M("while (i < 3) i++;"), E("(While (< i 3) (ExprStmt (post++ i)))"));
    ok("for with declaration", M("for (int i = 0; i < 3; i++) print i;"),
       E("(For (VarDecl int i 0) (< i 3) (post++ i) (Print i))"));
    ok("for with all parts empty", M("for (;;) { break; }"), E("(For _ _ _ (Block (Break)))"));
    ok("for with assignments", M("for (i = 0; ; i = i + 1) {}"),
       E("(For (Assign i 0) _ (Assign i (+ i 1)) (Block))"));
    ok("for without init value, prefix step", M("for (int i; i < 2; --i) continue;"),
       E("(For (VarDecl int i) (< i 2) (--pre i) (Continue))"));
    ok("for with array element step", M("for (a[0] = 1; a[0] < 3; a[0]++) {}"),
       E("(For (Assign (Index a 0) 1) (< (Index a 0) 3) (post++ (Index a 0)) (Block))"));
    ok("nested for loops", M("for (int i = 0; i < 2; i++) { for (int j = 0; j < 2; j++) { print j; } }"),
       E("(For (VarDecl int i 0) (< i 2) (post++ i) (Block (For (VarDecl int j 0) (< j 2) (post++ j) "
         "(Block (Print j)))))"));

    ok("function with params", "int add(int a, bool b) { return a; }",
       "(Program (Func int add (params (int a) (bool b)) (Block (Return a))))");
    ok("void function", "void f() {}", "(Program (Func void f (params) (Block)))");
    ok("recursive factorial",
       "int fact(int n) { if (n <= 1) { return 1; } return n * fact(n - 1); }",
       "(Program (Func int fact (params (int n)) (Block (If (<= n 1) (Block (Return 1))) "
       "(Return (* n (Call fact (- n 1)))))))");

    std::cout << "\n== syntax errors and recovery ==\n";
    err({"TA 8: missing ';' (exactly 1 error, next statement kept)",
         "int main() {\n    int x = 10\n    return 0;\n}\n", 1, 3, 5, "expected ';'", "(Return 0)"});
    err({"TA 9: missing ')' (exactly 1 error, body and return kept)",
         "int main() {\n    if (10 > 5 {\n        print 1;\n    }\n    return 0;\n}\n",
         1, 2, 16, "expected ')' after condition", "(Print 1)"});
    err({"TA 9b: the AST keeps the statement after the if",
         "int main() {\n    if (10 > 5 {\n        print 1;\n    }\n    return 0;\n}\n",
         1, 2, 16, "found '{'", "(Return 0)"});
    err({"TA 10: invalid expression", "int main() {\n    int x = 10 + * 5;\n    return 0;\n}\n",
         1, 2, 18, "expected an expression", "(Return 0)"});
    err({"TA 11: missing ')' in parameter list", "int sum(int a, int b {\n    return a + b;\n}\n",
         1, 1, 22, "after parameter list", "(Return (+ a b))"});
    err({"TA 13: '123abc' as declaration", "int main() {\n    int 123abc = 10;\n    return 0;\n}\n",
         1, 2, 9, "expected identifier", "(Return 0)"});

    err({"missing '}' at end of file is reported once",
         "int main() {\n    if (a) {\n        if (b) {\n            print 1;\n", 1, 5, 1, "expected '}'", ""});
    err({"missing '(' after if",
         "int main() {\n    if x > 5 { print 1; }\n    return 0;\n}\n", 1, 2, 8, "expected '('", "(Return 0)"});
    err({"missing ')' in while",
         "int main() {\n    while (i < 3 {\n        i++;\n    }\n    return 0;\n}\n",
         1, 2, 18, "after condition", "(post++ i)"});
    err({"missing ')' in for header",
         "int main() {\n    for (int i = 0; i < 3; i++ {\n        print i;\n    }\n    return 0;\n}\n",
         1, 2, -1, "after for clauses", "(Print i)"});
    err({"missing ';' after for init is one error, body kept",
         "int main() {\n    for (int i = 0 i < 3; i++) {\n        print i;\n    }\n    return 0;\n}\n",
         1, 2, 20, "expected ';'", "(Print i)"});
    err({"missing ';' after for init, statement after the loop kept",
         "int main() {\n    for (int i = 0 i < 3; i++) {\n        print i;\n    }\n    return 0;\n}\n",
         1, 2, 20, "expected ';'", "(Return 0)"});
    err({"missing ';' after for condition is one error, body kept",
         "int main() {\n    for (int i = 0; i < 3 i++) {\n        print i;\n    }\n    return 0;\n}\n",
         1, 2, 27, "expected ';'", "(Print i)"});
    err({"invalid step in for header is one error, body kept",
         "int main() {\n    for (int i = 0; i < 3; 5) {\n        print i;\n    }\n    return 0;\n}\n",
         1, 2, 28, "expected a loop step", "(Print i)"});
    err({"unclosed '(' in for condition is one error, body kept",
         "int main() {\n    for (int i = 0; i < (3; i++) {\n        print i;\n    }\n    return 0;\n}\n",
         1, 2, 27, "expected ')'", "(Print i)"});
    err({"for header error and a later error in its body are both reported",
         "int main() {\n    for (int i = 0 i < 3; i++) {\n        print i\n    }\n    return 0;\n}\n",
         2, 2, 20, "expected ';'", "(Return 0)"});
    err({"for header error in the inner of two nested loops",
         "int main() {\n    for (int i = 0; i < 2; i++) {\n        for (int j = 0 j < 2; j++) {\n"
         "            print j;\n        }\n    }\n    return 0;\n}\n",
         1, 3, -1, "expected ';'", "(Print j)"});
    err({"for header cut off by end of file is reported once",
         "int main() {\n    for (int i = 0", 1, 2, -1, "expected ';'", ""});
    err({"two for headers each missing a ';' (one error per loop)",
         "int main() {\n    for (int i = 0 i < 3; i++) { print i; }\n"
         "    for (int j = 0 j < 3; j++) { print j; }\n    return 0;\n}\n",
         2, 2, 20, "expected ';'", "(Print j)"});
    err({"for(for(...: repeated 'for (' is one error, body kept",
         "int main() {\n    for (for (int i = 0; i < 3; i++) {\n        print i;\n    }\n    return 0;\n}\n",
         1, 2, 10, "expected ';'", "(Print i)"});
    err({"for(for(...: repeated 'for (' keeps the statement after the loop",
         "int main() {\n    for (for (int i = 0; i < 3; i++) {\n        print i;\n    }\n    return 0;\n}\n",
         1, 2, 10, "expected ';'", "(Return 0)"});
    err({"for(for(;;): inner header with empty parts",
         "int main() {\n    for (for (;;) {\n        print i;\n    }\n    return 0;\n}\n",
         1, 2, 10, "expected ';'", "(Return 0)"});
    err({"'for for (': first 'for' lost, second loop kept",
         "int main() {\n    for for (int i = 0; i < 3; i++) {\n        print i;\n    }\n    return 0;\n}\n",
         1, 2, 9, "expected '('", "(For (VarDecl int i 0) (< i 3) (post++ i) (Block (Print i)))"});
    err({"missing '(' after for is one error, whole loop kept",
         "int main() {\n    for int i = 0; i < 3; i++) {\n        print i;\n    }\n    return 0;\n}\n",
         1, 2, 9, "expected '(' after 'for'", "(For (VarDecl int i 0) (< i 3) (post++ i) (Block (Print i)))"});
    err({"both '(' and ')' missing in a for header: loop structure kept",
         "int main() {\n    for int i = 0; i < 3; i++ {\n        print i;\n    }\n    return 0;\n}\n",
         2, 2, 9, "expected '(' after 'for'", "(For (VarDecl int i 0) (< i 3) (post++ i) (Block (Print i)))"});
    err({"missing '(' after for, statement after the loop kept",
         "int main() {\n    for int i = 0; i < 3; i++) {\n        print i;\n    }\n    return 0;\n}\n",
         1, 2, 9, "expected '('", "(Return 0)"});
    err({"'final' in a for init is not allowed",
         "int main() {\n    for (final int i = 0; i < 3; i++) {\n        print i;\n    }\n    return 0;\n}\n",
         1, 2, 10, "expected ';'", "(Print i)"});
    err({"declaration with a comma is not in the grammar",
         "int main() {\n    int x = 1, y = 2;\n    return 0;\n}\n", 1, 2, 14, "expected ';'", "(Return 0)"});
    err({"'else' after a for loop without 'if'",
         "int main() {\n    for (int i = 0; i < 3; i++) print i;\n    else print 2;\n    return 0;\n}\n",
         1, 3, 5, "expected a statement", "(Return 0)"});
    err({"'else' after a while loop without 'if'",
         "int main() {\n    while (a) b = 1;\n    else b = 2;\n    return 0;\n}\n",
         1, 3, 5, "expected a statement", "(Return 0)"});
    err({"lost '{' of a block: leftover tokens at top level give one error",
         "int main() {\n    if (a)\n        print 1;\n    }\n    return 0;\n}\n",
         1, 5, 5, "expected a declaration", ""});
    err({"lost '{' of an initializer list: the first error is the real cause",
         "int main() {\n    int a[3] = 1, 2, 3};\n    print 1;\n    return 0;\n}\n",
         2, 2, 17, "expected ';'", ""});
    err({"junk at top level, then a valid function is still parsed",
         "x = 5; y = 6;\nint g() { return 1; }", 1, 1, 1, "expected a declaration", "(Func int g"});
    err({"'=' used inside a condition",
         "int main() {\n    if (x = 5) { print 1; }\n    return 0;\n}\n", 1, 2, 11, "assignment", "(Return 0)"});
    err({"missing ';' then missing ')' (two independent errors)",
         "int main() {\n    int x = 10\n    if (x > 1 {\n        print 1;\n    }\n    return 0;\n}\n",
         2, 3, 5, "expected ';'", "(Return 0)"});
    err({"missing ';' before '}' keeps the statement",
         "int main() {\n    print 1\n}\n", 1, 3, 1, "expected ';'", "(Print 1)"});
    err({"two statements on one line without ';' do not both vanish",
         "int main() {\n    int x = 1 int y = 2;\n    return 0;\n}\n", 1, 2, -1, "expected ';'", "(Return 0)"});

    err({"error in if-condition does not orphan the else",
         "int main() {\n    if (x = 5) { print 1; } else { print 2; }\n    return 0;\n}\n",
         1, 2, 11, "assignment", "(Return 0)"});
    err({"error in then-branch does not orphan the else",
         "int main() {\n    if (y) z = ; else w = 1;\n    return 0;\n}\n",
         1, 2, 16, "expected an expression", "(Return 0)"});
    err({"init list: trailing comma does not close the function",
         "int main() {\n    int a[2] = {1, 2,};\n    return 0;\n}\n", 1, 2, 22, "expected an expression", "(Return 0)"});
    err({"init list: missing '}' before ';'",
         "int main() { int a[2] = {1, 2; print 1; return 0; }", 1, 1, -1, "expected '}'", "(Print 1)"});
    err({"array without size", "int main() {\n    int b[] = {1};\n    return 0;\n}\n",
         1, 2, 11, "expected integer literal", "(Return 0)"});
    err({"array size too large", "int a[99999999999999999999];", 1, 1, -1, "too large", ""});

    err({"empty statement is not in the grammar", "int main() {\n    ;\n    return 0;\n}\n",
         1, 2, 5, "expected a statement", "(Return 0)"});
    err({"'else' without 'if'", "int main() {\n    else x = 1;\n    return 0;\n}\n",
         1, 2, 5, "expected a statement", "(Return 0)"});
    err({"'void' variable", "int main() {\n    void x;\n    return 0;\n}\n",
         1, 2, 5, "expected a statement", "(Return 0)"});
    err({"unclosed call argument list", "int main() {\n    f(1, 2;\n    return 0;\n}\n",
         1, 2, 11, "expected ')'", "(Return 0)"});
    err({"two postfix operators", "int main() {\n    a++ ++;\n    return 0;\n}\n",
         1, 2, 9, "expected ';'", "(Return 0)"});
    err({"assignment is not an expression", "int main() {\n    x = y = 3;\n    return 0;\n}\n",
         1, 2, 11, "expected ';'", "(Return 0)"});
    err({"call as assignment target", "int main() {\n    f(x) = 3;\n    return 0;\n}\n",
         1, 2, 10, "invalid assignment target", "(Return 0)"});
    err({"statement outside a function", "x = 5;\nint y;", 1, 1, 1, "expected a declaration", "(VarDecl int y)"});
    err({"broken function header; next function still parsed", "int f( { }\nint g() { return 1; }",
         1, 1, 8, "expected 'int' or 'bool'", "(Func int g"});
    err({"missing '{' before function body is one error",
         "int f() return 0; }\nint g() { return 1; }", 1, 1, 9, "expected '{' before function body", "(Func int g"});
    err({"missing '{' keeps the whole body",
         "int f(int a)\n    int x = a;\n    return x;\n}\n", 1, 2, 5, "expected '{'", "(Return x)"});
    err({"prototype without body is one error, next function kept",
         "int f();\nint g() { return 1; }", 1, 1, 8, "expected '{'", "(Func int g"});
    err({"missing '}' before the next function is one error",
         "int f() {\n    return 1;\nint g() {\n    return 2;\n}\n", 1, 3, 1, "functions cannot be nested", "(Func int g"});
    err({"missing '}' before the next function keeps the first function",
         "int f() {\n    return 0;\n\nint g() {\n    return 1;\n}\n", 1, 4, 1, "expected '}' before function 'g'",
         "(Func int f (params) (Block (Return 0)))"});
    err({"missing '}' of an inner block before the next function",
         "int f() {\n    if (a) {\n        print 1;\nint g() {\n    return 1;\n}\n", 1, 4, 1,
         "expected '}' before function 'g'", "(If a (Block (Print 1)))"});
    err({"missing '}' before a void function",
         "int f() {\n    return 0;\nvoid g() {\n}\n", 1, 3, 1, "expected '}' before function 'g'", "(Func void g"});
    err({"missing '}' at end of file keeps the function",
         "int main() {\n    print 1;\n", 1, 3, 1, "expected '}'", "(Print 1)"});
    err({"independent error and a stray '}' are both reported",
         "int f() {\n    int x = ;\n}\n}\n\nint g() {\n    return 1;\n}\n", 2, 2, 13, "expected an expression", "(Func int g"});
    err({"stray '}' after a complete function is one error",
         "int f() { return 0; }\n}\nint g() { return 1; }", 1, 2, 1, "expected a declaration", "(Func int g"});
    err({"several stray tokens in a row are one error",
         "int f() { return 0; }\nreturn 0; }\nint g() { return 1; }", 1, 2, 1, "expected a declaration", "(Func int g"});
    err({"errors in two different functions are both reported",
         "int f() { int x = ; }\nint g() { int y = ; }", 2, 1, -1, "expected an expression", "(Func int g"});

    std::cout << "\n" << passed << " passed, " << failed << " failed\n";
    return failed == 0 ? 0 : 1;
}
