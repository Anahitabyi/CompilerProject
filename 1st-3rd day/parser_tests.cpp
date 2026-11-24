// Day 2: declarations parsed from MANUAL tokens and from the real scanner.
// Day 3: expressions (precedence, associativity, parentheses, calls, indexing, ++/--).
#include <string>
#include <vector>

#include "minic/parser.hpp"
#include "minic/scanner.hpp"
#include "test_util.hpp"

using namespace minic;
using testutil::expectEq;

// ---------- helpers ----------
static std::string programDump(const std::string& src, DumpOptions o = {}) {
    Parser p(scan(src));
    auto prog = p.parseProgram();
    return dump(*prog, o);
}

static std::string programErrors(const std::string& src) {
    Parser p(scan(src));
    p.parseProgram();
    std::string out;
    for (const auto& e : p.errors()) out += (out.empty() ? "" : " | ") + e.toString();
    return out.empty() ? "<no errors>" : out;
}

// dump of one expression; a syntax error or unconsumed input is shown in the result
static std::string exprDump(const std::vector<Token>& tokens, DumpOptions o = {}) {
    try {
        Parser p(tokens);
        auto e = p.parseExpression();
        std::string s = dump(*e, o);
        if (!p.atEnd()) s += " <leftover:" + p.current().lexeme + ">";
        return s;
    } catch (const SyntaxError& e) {
        return e.toString();
    }
}
static std::string exprDump(const std::string& src, DumpOptions o = {}) { return exprDump(scan(src), o); }

int main() {
    // ================= Day 2: declarations =================
    // tokens written by hand, exactly as the scanner contract lists them for  int x = 2;
    std::vector<Token> manual = {{"KW_INT", "int", 1, 1}, {"IDENT", "x", 1, 5},      {"ASSIGN", "=", 1, 7},
                                 {"INT_LITERAL", "2", 1, 9}, {"SEMICOLON", ";", 1, 10}, {"EOF", "", 1, 11}};
    {
        Parser p(manual);
        auto prog = p.parseProgram();
        expectEq("manual tokens", dump(*prog), "(Program (VarDecl int x (Literal int 2)))");
        expectEq("manual tokens: no errors", std::to_string(p.errors().size()), "0");
    }
    {
        manual.pop_back();  // parser appends the missing EOF itself
        Parser p(manual);
        expectEq("manual tokens without EOF", dump(*p.parseProgram()), "(Program (VarDecl int x (Literal int 2)))");
    }
    expectEq("real scanner", programDump("int x = 2;"), "(Program (VarDecl int x (Literal int 2)))");
    expectEq("positions", programDump("int x = 2;", {true, false}),
             "(Program @1:1 (VarDecl int x @1:1 (Literal int 2 @1:9)))");
    expectEq("positions, two lines", programDump("int x;\nint y;", {true, false}),
             "(Program @1:1 (VarDecl int x @1:1) (VarDecl int y @2:1))");
    expectEq("no initializer", programDump("int x;"), "(Program (VarDecl int x))");
    expectEq("bool true", programDump("bool b = true;"), "(Program (VarDecl bool b (Literal bool true)))");
    expectEq("bool false", programDump("bool f = false;"), "(Program (VarDecl bool f (Literal bool false)))");
    expectEq("two declarations", programDump("int x = 1; bool b;"),
             "(Program (VarDecl int x (Literal int 1)) (VarDecl bool b))");
    expectEq("initializer is an expression", programDump("int x = 2 + 3;"),
             "(Program (VarDecl int x (BinaryExpr + (Literal int 2) (Literal int 3))))");
    expectEq("empty program", programDump(""), "(Program)");

    // arrays
    expectEq("array", programDump("int a[3];"), "(Program (VarDecl int a[3]))");
    expectEq("array with list", programDump("int a[3] = {1, 2, 3};"),
             "(Program (VarDecl int a[3] (InitList (Literal int 1) (Literal int 2) (Literal int 3))))");
    expectEq("bool array with list", programDump("bool s[2] = {true, false};"),
             "(Program (VarDecl bool s[2] (InitList (Literal bool true) (Literal bool false))))");
    // type mismatches between declaration form and initializer are SEMANTIC errors: they parse
    expectEq("scalar with list parses", programDump("int x = {1, 2};"),
             "(Program (VarDecl int x (InitList (Literal int 1) (Literal int 2))))");
    expectEq("array with scalar parses", programDump("int a[3] = 5;"),
             "(Program (VarDecl int a[3] (Literal int 5)))");

    // syntax errors in declarations
    expectEq("missing ;", programErrors("int x = 2"),
             "syntax error [1:10]: expected ';' but found end of input");
    expectEq("missing name", programErrors("int = 5;"),
             "syntax error [1:5]: expected identifier but found '='");
    expectEq("missing array size", programErrors("int a[] ;"),
             "syntax error [1:7]: expected integer literal as array size but found ']'");
    expectEq("missing ]", programErrors("int a[3 ;"), "syntax error [1:9]: expected ']' but found ';'");
    expectEq("missing value", programErrors("int x = ;"),
             "syntax error [1:9]: expected an expression but found ';'");
    expectEq("empty list", programErrors("int a[2] = {};"),
             "syntax error [1:13]: expected an expression but found '}'");
    expectEq("literal too large", programErrors("int x = 99999999999;"),
             "syntax error [1:9]: integer literal 99999999999 is too large (maximum is 2147483647)");
    expectEq("statement at top level", programErrors("x = 3;"),
             "syntax error [1:1]: expected a declaration but found 'x'");
    expectEq("function (not yet)", programErrors("int f() { }"),
             "syntax error [1:6]: function declarations are not supported yet");

    // error recovery: both errors are reported and the good declaration survives
    expectEq("recovery: two errors", programErrors("int x = ;\nint y = 3;\nint = 4;"),
             "syntax error [1:9]: expected an expression but found ';' | "
             "syntax error [3:5]: expected identifier but found '='");
    expectEq("recovery: good declaration kept", programDump("int x = ;\nint y = 3;\nint = 4;"),
             "(Program (VarDecl int y (Literal int 3)))");
    expectEq("recovery: restart at type keyword", programDump("int int x;"),
             "(Program (VarDecl int x))");

    // ================= Day 3: expressions =================
    // precedence: * binds tighter than +  -> root is +, right child is *
    expectEq("2 + 3 * 4", exprDump("2 + 3 * 4"),
             "(BinaryExpr + (Literal int 2) (BinaryExpr * (Literal int 3) (Literal int 4)))");
    expectEq("2 + 3 * 4 positions", exprDump("2 + 3 * 4", {true, false}),
             "(BinaryExpr + @1:3 (Literal int 2 @1:1) (BinaryExpr * @1:7 (Literal int 3 @1:5) (Literal int 4 @1:9)))");
    expectEq("2 * 3 + 4", exprDump("2 * 3 + 4"),
             "(BinaryExpr + (BinaryExpr * (Literal int 2) (Literal int 3)) (Literal int 4))");
    expectEq("2 + 3 * 4 - 5", exprDump("2 + 3 * 4 - 5"),
             "(BinaryExpr - (BinaryExpr + (Literal int 2) (BinaryExpr * (Literal int 3) (Literal int 4))) (Literal int 5))");
    // parentheses change the tree and leave no node of their own
    expectEq("(2 + 3) * 4", exprDump("(2 + 3) * 4"),
             "(BinaryExpr * (BinaryExpr + (Literal int 2) (Literal int 3)) (Literal int 4))");
    expectEq("((7))", exprDump("((7))"), "(Literal int 7)");
    // left associativity
    expectEq("8 - 3 - 2", exprDump("8 - 3 - 2"),
             "(BinaryExpr - (BinaryExpr - (Literal int 8) (Literal int 3)) (Literal int 2))");
    expectEq("2 * 3 % 4", exprDump("2 * 3 % 4"),
             "(BinaryExpr % (BinaryExpr * (Literal int 2) (Literal int 3)) (Literal int 4))");
    expectEq("a < b < c parses", exprDump("a < b < c"),
             "(BinaryExpr < (BinaryExpr < (Identifier a) (Identifier b)) (Identifier c))");
    // logical / relational / equality levels
    expectEq("a or b and c", exprDump("a or b and c"),
             "(BinaryExpr or (Identifier a) (BinaryExpr and (Identifier b) (Identifier c)))");
    expectEq("a == b < c", exprDump("a == b < c"),
             "(BinaryExpr == (Identifier a) (BinaryExpr < (Identifier b) (Identifier c)))");
    expectEq("a < b and c == d or not e", exprDump("a < b and c == d or not e"),
             "(BinaryExpr or (BinaryExpr and (BinaryExpr < (Identifier a) (Identifier b)) "
             "(BinaryExpr == (Identifier c) (Identifier d))) (UnaryExpr not (Identifier e)))");
    expectEq("1 + 2 == 3 and x", exprDump("1 + 2 == 3 and x"),
             "(BinaryExpr and (BinaryExpr == (BinaryExpr + (Literal int 1) (Literal int 2)) (Literal int 3)) (Identifier x))");
    expectEq("a != b", exprDump("a != b"), "(BinaryExpr != (Identifier a) (Identifier b))");
    expectEq("a >= b", exprDump("a >= b"), "(BinaryExpr >= (Identifier a) (Identifier b))");
    expectEq("true and false", exprDump("true and false"),
             "(BinaryExpr and (Literal bool true) (Literal bool false))");
    // unary operators bind tighter than * and ==
    expectEq("-x * y", exprDump("-x * y"),
             "(BinaryExpr * (UnaryExpr neg (Identifier x)) (Identifier y))");
    expectEq("not a == b", exprDump("not a == b"),
             "(BinaryExpr == (UnaryExpr not (Identifier a)) (Identifier b))");
    expectEq("- -3", exprDump("- -3"), "(UnaryExpr neg (UnaryExpr neg (Literal int 3)))");
    expectEq("x - -y", exprDump("x - -y"),
             "(BinaryExpr - (Identifier x) (UnaryExpr neg (Identifier y)))");
    // ++ / --
    expectEq("++i", exprDump("++i"), "(UnaryExpr preinc (Identifier i))");
    expectEq("--i", exprDump("--i"), "(UnaryExpr predec (Identifier i))");
    expectEq("i++", exprDump("i++"), "(UnaryExpr postinc (Identifier i))");
    expectEq("i--", exprDump("i--"), "(UnaryExpr postdec (Identifier i))");
    expectEq("x++ + ++y", exprDump("x++ + ++y"),
             "(BinaryExpr + (UnaryExpr postinc (Identifier x)) (UnaryExpr preinc (Identifier y)))");
    expectEq("++i++ parses (semantic error later)", exprDump("++i++"),
             "(UnaryExpr preinc (UnaryExpr postinc (Identifier i)))");
    expectEq("i++ ++ leaves input", exprDump("i++ ++"), "(UnaryExpr postinc (Identifier i)) <leftover:++>");
    expectEq("x--y is  x -- y", exprDump("x--y"), "(UnaryExpr postdec (Identifier x)) <leftover:y>");
    // calls and indexing
    expectEq("f()", exprDump("f()"), "(CallExpr f)");
    expectEq("f(1, a + 2)", exprDump("f(1, a + 2)"),
             "(CallExpr f (Literal int 1) (BinaryExpr + (Identifier a) (Literal int 2)))");
    expectEq("f(g(1))", exprDump("f(g(1))"), "(CallExpr f (CallExpr g (Literal int 1)))");
    expectEq("n * factorial(n - 1)", exprDump("n * factorial(n - 1)"),
             "(BinaryExpr * (Identifier n) (CallExpr factorial (BinaryExpr - (Identifier n) (Literal int 1))))");
    expectEq("a[i + 1]", exprDump("a[i + 1]"),
             "(ArrayAccess a (BinaryExpr + (Identifier i) (Literal int 1)))");
    expectEq("a[0] * 2", exprDump("a[0] * 2"),
             "(BinaryExpr * (ArrayAccess a (Literal int 0)) (Literal int 2))");
    expectEq("a[b[0]]", exprDump("a[b[0]]"), "(ArrayAccess a (ArrayAccess b (Literal int 0)))");
    expectEq("a[i]++", exprDump("a[i]++"), "(UnaryExpr postinc (ArrayAccess a (Identifier i)))");
    // string literal (the scanner does not produce it yet -> manual tokens)
    expectEq("string with quotes", exprDump(std::vector<Token>{{"STRING_LITERAL", "\"hi\"", 1, 1}, {"EOF", "", 1, 5}}),
             "(Literal string \"hi\")");
    expectEq("string without quotes", exprDump(std::vector<Token>{{"STRING_LITERAL", "hi", 1, 1}, {"EOF", "", 1, 3}}),
             "(Literal string \"hi\")");
    // limits
    expectEq("largest int", exprDump("2147483647"), "(Literal int 2147483647)");
    expectEq("int too large", exprDump("2147483648"),
             "syntax error [1:1]: integer literal 2147483648 is too large (maximum is 2147483647)");

    // syntax errors in expressions
    expectEq("2 +", exprDump("2 +"), "syntax error [1:4]: expected an expression but found end of input");
    expectEq("(2 + 3", exprDump("(2 + 3"), "syntax error [1:7]: expected ')' but found end of input");
    expectEq("f(1,", exprDump("f(1,"), "syntax error [1:5]: expected an expression but found end of input");
    expectEq("f(1,)", exprDump("f(1,)"), "syntax error [1:5]: expected an expression but found ')'");
    expectEq("a[1", exprDump("a[1"), "syntax error [1:4]: expected ']' but found end of input");
    expectEq("* 3", exprDump("* 3"), "syntax error [1:1]: expected an expression but found '*'");
    expectEq(")", exprDump(")"), "syntax error [1:1]: expected an expression but found ')'");
    expectEq("2 3 leaves input", exprDump("2 3"), "(Literal int 2) <leftover:3>");

    return testutil::finish();
}
