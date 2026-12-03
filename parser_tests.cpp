// parser_tests.cpp  -  Person 2 (Parser + AST) stand-alone tests.  Grammar: MiniC V10.
// They do NOT use the scanner: tokens are written by hand as text, so the
// parser can be tested before it is connected to Person 1's Lexer.
//
// Build:  g++ -std=c++17 -Iinclude src/parser.cpp tests/parser_tests.cpp -o parser_tests
// Run  :  ./parser_tests
//
// ---------------------------------------------------------------------
// ADAPTER - the only part you may need to edit to match your real API.
// Assumed API (minic/parser.hpp):
//   struct minic::ParseError  { int line; int column; std::string message; };
//   struct minic::ParseResult { std::unique_ptr<Program> ast;   // may be null
//                               std::vector<ParseError> errors; };
//   minic::ParseResult minic::parse(const std::vector<minic::Token>&);
//   std::string        minic::dump(const Program&);   // S-expression below
// minic::Token is the scanner's struct { category, lexeme, line, column }.
// ---------------------------------------------------------------------
#include "minic/scanner.hpp"
#include "minic/parser.hpp"

#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

struct Result {
    std::string tree;
    std::vector<minic::ParseError> errors;
};

static Result run(const std::vector<minic::Token>& tokens) {
    auto r = minic::parse(tokens);
    return {r.ast ? minic::dump(*r.ast) : std::string(), r.errors};
}
// ---------------------------------------------------------------------

/* Dump format (the contract with Person 3 for the AST shape):
   (Program d...)                    (VarDecl int x [init])   (VarDecl int[3] a [init])
   (ConstDecl int x e)               (init e1 e2 ...)  for brace lists
   (Func ret name (params (int a) (bool b)) (Block ...))
   (Block s...)  (Assign target e)  (ExprStmt e)  (Print e)  (Return [e])
   (Break) (Continue)  (If c then [else])  (While c body)
       V9: the then / else parts of an If and the bodies of While / For are ANY
       Statement, dumped as parsed (nothing is wrapped in a Block);
       "else if" is an If in the else slot.
   (For init cond post body)   with  _  for a missing part
       for-init / for-post are dumped WITHOUT ExprStmt: (VarDecl ..), (Assign ..), (post++ i)
   Expressions: x   5   true   "str"   (+ a b) (- a b) (* ..) (/ ..) (% ..)
       (< ..) (<= ..) (> ..) (>= ..) (== ..) (!= ..) (and ..) (or ..)
       (neg e) (not e) (++pre e) (--pre e) (post++ e) (post-- e)
       (Call f args...)  (Index a i)
   Parentheses leave no node.                                              */

// ---------------- token mini-language ----------------
// "KW_INT IDENT:x ASSIGN INT_LITERAL:2 SEMICOLON"
//  - CATEGORY            -> default lexeme for fixed tokens
//  - CATEGORY:lexeme     -> explicit lexeme (needed for IDENT / literals)
// line is always 1, column = position in the list (1,2,3...), EOF is added.
static const std::map<std::string, std::string> kLexeme = {
    {"KW_INT", "int"}, {"KW_BOOL", "bool"}, {"KW_VOID", "void"},
    {"KW_FINAL", "final"}, {"KW_IF", "if"}, {"KW_ELSE", "else"},
    {"KW_WHILE", "while"}, {"KW_FOR", "for"}, {"KW_RETURN", "return"},
    {"KW_PRINT", "print"}, {"KW_TRUE", "true"}, {"KW_FALSE", "false"},
    {"KW_AND", "and"}, {"KW_OR", "or"}, {"KW_NOT", "not"},
    {"KW_BREAK", "break"}, {"KW_CONTINUE", "continue"},
    {"ASSIGN", "="}, {"EQ", "=="}, {"NE", "!="}, {"LT", "<"}, {"LE", "<="},
    {"GT", ">"}, {"GE", ">="}, {"PLUS", "+"}, {"MINUS", "-"}, {"STAR", "*"},
    {"SLASH", "/"}, {"PERCENT", "%"}, {"INC", "++"}, {"DEC", "--"},
    {"LPAREN", "("}, {"RPAREN", ")"}, {"LBRACK", "["}, {"RBRACK", "]"},
    {"LBRACE", "{"}, {"RBRACE", "}"}, {"SEMICOLON", ";"}, {"COMMA", ","}};

static std::vector<minic::Token> toks(const std::string& spec) {
    std::vector<minic::Token> out;
    std::istringstream in(spec);
    std::string word;
    int col = 1;
    while (in >> word) {
        auto p = word.find(':');
        std::string cat = word.substr(0, p), lex;
        if (p != std::string::npos) lex = word.substr(p + 1);
        else {
            auto it = kLexeme.find(cat);
            lex = it != kLexeme.end() ? it->second : cat;
        }
        out.push_back({cat, lex, 1, col++});
    }
    out.push_back({"EOF", "", 1, col});
    return out;
}

// ---------------- tiny test framework ----------------
static int g_pass = 0, g_fail = 0;

static void report(bool ok, const std::string& name, const std::string& detail = "") {
    if (ok) { ++g_pass; std::cout << "PASS  " << name << "\n"; }
    else    { ++g_fail; std::cout << "FAIL  " << name << "\n" << detail; }
}

// whole program, expect exact tree and no errors
static void checkProgram(const std::string& name, const std::string& spec,
                         const std::string& expected) {
    Result r = run(toks(spec));
    bool ok = r.errors.empty() && r.tree == expected;
    std::ostringstream d;
    d << "      expected: " << expected << "\n      actual  : " << r.tree << "\n";
    for (auto& e : r.errors)
        d << "      error   : " << e.line << ":" << e.column << " " << e.message << "\n";
    report(ok, name, d.str());
}

// whole program, expect a syntax error whose FIRST error is at column `col`
static void checkProgramError(const std::string& name, const std::string& spec,
                              int col, const std::string& msgPart = "") {
    Result r = run(toks(spec));
    bool ok = !r.errors.empty() && r.errors[0].column == col &&
              r.errors[0].message.find(msgPart) != std::string::npos;
    std::ostringstream d;
    d << "      expected first error at column " << col
      << (msgPart.empty() ? "" : " containing '" + msgPart + "'") << "\n";
    if (r.errors.empty()) d << "      actual  : NO ERROR (tree: " << r.tree << ")\n";
    for (auto& e : r.errors)
        d << "      actual  : " << e.line << ":" << e.column << " " << e.message << "\n";
    report(ok, name, d.str());
}

// statements are wrapped:  void f() { <body> }
static const std::string kWrapHead = "KW_VOID IDENT:f LPAREN RPAREN LBRACE ";
static const int kOffset = 5;  // body token k (1-based) has column kOffset + k

static std::string wrapTree(const std::string& body) {
    return "(Program (Func void f (params) (Block" + (body.empty() ? "" : " " + body) + ")))";
}
static void checkStmt(const std::string& name, const std::string& bodySpec,
                      const std::string& expectedBody) {
    checkProgram(name, kWrapHead + bodySpec + " RBRACE", wrapTree(expectedBody));
}
static void checkStmtError(const std::string& name, const std::string& bodySpec,
                           int bodyCol, const std::string& msgPart = "") {
    checkProgramError(name, kWrapHead + bodySpec + " RBRACE", kOffset + bodyCol, msgPart);
}

int main() {
    // ================= 1. top-level declarations =================
    checkProgram("global var with init",
                 "KW_INT IDENT:x ASSIGN INT_LITERAL:2 SEMICOLON",
                 "(Program (VarDecl int x 2))");
    checkProgram("global var no init",
                 "KW_INT IDENT:x SEMICOLON",
                 "(Program (VarDecl int x))");
    checkProgram("global bool",
                 "KW_BOOL IDENT:b ASSIGN KW_TRUE SEMICOLON",
                 "(Program (VarDecl bool b true))");
    checkProgram("global array with list",
                 "KW_INT IDENT:a LBRACK INT_LITERAL:3 RBRACK ASSIGN LBRACE INT_LITERAL:1 COMMA INT_LITERAL:2 COMMA INT_LITERAL:3 RBRACE SEMICOLON",
                 "(Program (VarDecl int[3] a (init 1 2 3)))");
    checkProgram("global array no init",
                 "KW_INT IDENT:a LBRACK INT_LITERAL:10 RBRACK SEMICOLON",
                 "(Program (VarDecl int[10] a))");
    checkProgram("final constant",
                 "KW_FINAL KW_INT IDENT:MAX ASSIGN INT_LITERAL:100 SEMICOLON",
                 "(Program (ConstDecl int MAX 100))");
    checkProgram("empty program", "", "(Program)");
    checkProgram("void function, no params",
                 "KW_VOID IDENT:f LPAREN RPAREN LBRACE RBRACE",
                 "(Program (Func void f (params) (Block)))");
    checkProgram("function with two params and return",
                 "KW_INT IDENT:add LPAREN KW_INT IDENT:a COMMA KW_BOOL IDENT:b RPAREN LBRACE KW_RETURN IDENT:a PLUS IDENT:b SEMICOLON RBRACE",
                 "(Program (Func int add (params (int a) (bool b)) (Block (Return (+ a b)))))");
    checkProgram("global then function then global",
                 "KW_INT IDENT:g SEMICOLON KW_VOID IDENT:f LPAREN RPAREN LBRACE RBRACE KW_BOOL IDENT:h SEMICOLON",
                 "(Program (VarDecl int g) (Func void f (params) (Block)) (VarDecl bool h))");
    checkProgram("recursive factorial",
                 "KW_INT IDENT:fact LPAREN KW_INT IDENT:n RPAREN LBRACE "
                 "KW_IF LPAREN IDENT:n LE INT_LITERAL:1 RPAREN LBRACE KW_RETURN INT_LITERAL:1 SEMICOLON RBRACE "
                 "KW_RETURN IDENT:n STAR IDENT:fact LPAREN IDENT:n MINUS INT_LITERAL:1 RPAREN SEMICOLON RBRACE",
                 "(Program (Func int fact (params (int n)) (Block (If (<= n 1) (Block (Return 1))) (Return (* n (Call fact (- n 1)))))))");

    // ================= 2. simple statements =================
    checkStmt("local var", "KW_INT IDENT:x ASSIGN INT_LITERAL:1 SEMICOLON", "(VarDecl int x 1)");
    checkStmt("local const", "KW_FINAL KW_BOOL IDENT:c ASSIGN KW_FALSE SEMICOLON", "(ConstDecl bool c false)");
    checkStmt("assignment", "IDENT:x ASSIGN INT_LITERAL:5 SEMICOLON", "(Assign x 5)");
    checkStmt("array element assignment",
              "IDENT:a LBRACK IDENT:i PLUS INT_LITERAL:1 RBRACK ASSIGN INT_LITERAL:5 SEMICOLON",
              "(Assign (Index a (+ i 1)) 5)");
    checkStmt("print without parens", "KW_PRINT IDENT:x SEMICOLON", "(Print x)");
    checkStmt("print with parens (no extra node)", "KW_PRINT LPAREN IDENT:x RPAREN SEMICOLON", "(Print x)");
    checkStmt("print string", "KW_PRINT STRING_LITERAL:\"hi\" SEMICOLON", "(Print \"hi\")");
    checkStmt("return void", "KW_RETURN SEMICOLON", "(Return)");
    checkStmt("break and continue", "KW_BREAK SEMICOLON KW_CONTINUE SEMICOLON", "(Break) (Continue)");
    checkStmt("nested block", "LBRACE LBRACE RBRACE RBRACE", "(Block (Block))");
    checkStmt("call statement", "IDENT:foo LPAREN INT_LITERAL:1 COMMA IDENT:x RPAREN SEMICOLON",
              "(ExprStmt (Call foo 1 x))");
    checkStmt("call without args", "IDENT:foo LPAREN RPAREN SEMICOLON", "(ExprStmt (Call foo))");
    checkStmt("expression statement", "IDENT:x PLUS INT_LITERAL:1 SEMICOLON", "(ExprStmt (+ x 1))");

    // ================= 3. expressions: precedence / associativity =================
    checkStmt("precedence * over +",
              "IDENT:x ASSIGN INT_LITERAL:2 PLUS INT_LITERAL:3 STAR INT_LITERAL:4 SEMICOLON",
              "(Assign x (+ 2 (* 3 4)))");
    checkStmt("left associativity of -",
              "IDENT:x ASSIGN INT_LITERAL:8 MINUS INT_LITERAL:3 MINUS INT_LITERAL:2 SEMICOLON",
              "(Assign x (- (- 8 3) 2))");
    checkStmt("left associativity of /",
              "IDENT:x ASSIGN INT_LITERAL:8 SLASH INT_LITERAL:4 SLASH INT_LITERAL:2 SEMICOLON",
              "(Assign x (/ (/ 8 4) 2))");
    checkStmt("parentheses override",
              "IDENT:x ASSIGN LPAREN INT_LITERAL:2 PLUS INT_LITERAL:3 RPAREN STAR INT_LITERAL:4 SEMICOLON",
              "(Assign x (* (+ 2 3) 4))");
    checkStmt("or / and / not",
              "IDENT:b ASSIGN KW_TRUE KW_OR KW_FALSE KW_AND KW_NOT IDENT:c SEMICOLON",
              "(Assign b (or true (and false (not c))))");
    checkStmt("relational binds tighter than ==",
              "IDENT:b ASSIGN IDENT:a LT INT_LITERAL:3 EQ KW_TRUE SEMICOLON",
              "(Assign b (== (< a 3) true))");
    checkStmt("remainder and !=",
              "IDENT:b ASSIGN IDENT:a PERCENT INT_LITERAL:2 NE INT_LITERAL:0 SEMICOLON",
              "(Assign b (!= (% a 2) 0))");
    checkStmt("unary minus binds tighter than *",
              "IDENT:x ASSIGN MINUS IDENT:a STAR IDENT:b SEMICOLON",
              "(Assign x (* (neg a) b))");
    checkStmt("not binds tighter than ==",
              "IDENT:r ASSIGN KW_NOT IDENT:a EQ IDENT:c SEMICOLON",
              "(Assign r (== (not a) c))");

    // ================= 4. ++ / -- =================
    checkStmt("postfix ++ statement", "IDENT:i INC SEMICOLON", "(ExprStmt (post++ i))");
    checkStmt("prefix ++ statement", "INC IDENT:i SEMICOLON", "(ExprStmt (++pre i))");
    checkStmt("postfix on array element", "IDENT:a LBRACK INT_LITERAL:2 RBRACK DEC SEMICOLON",
              "(ExprStmt (post-- (Index a 2)))");
    checkStmt("y = x++", "IDENT:y ASSIGN IDENT:x INC SEMICOLON", "(Assign y (post++ x))");
    checkStmt("z = ++i + 1", "IDENT:z ASSIGN INC IDENT:i PLUS INT_LITERAL:1 SEMICOLON",
              "(Assign z (+ (++pre i) 1))");

    // ================= 5. if / else (v5) =================
    checkStmt("if",
              "KW_IF LPAREN IDENT:c RPAREN LBRACE IDENT:x ASSIGN INT_LITERAL:1 SEMICOLON RBRACE",
              "(If c (Block (Assign x 1)))");
    checkStmt("if else",
              "KW_IF LPAREN IDENT:c RPAREN LBRACE IDENT:x ASSIGN INT_LITERAL:1 SEMICOLON RBRACE "
              "KW_ELSE LBRACE IDENT:x ASSIGN INT_LITERAL:2 SEMICOLON RBRACE",
              "(If c (Block (Assign x 1)) (Block (Assign x 2)))");
    checkStmt("else if chain",
              "KW_IF LPAREN IDENT:a RPAREN LBRACE RBRACE "
              "KW_ELSE KW_IF LPAREN IDENT:b RPAREN LBRACE RBRACE "
              "KW_ELSE LBRACE RBRACE",
              "(If a (Block) (If b (Block) (Block)))");
    checkStmt("else belongs to OUTER if (inner closed by braces)",
              "KW_IF LPAREN IDENT:a RPAREN LBRACE KW_IF LPAREN IDENT:b RPAREN LBRACE RBRACE RBRACE "
              "KW_ELSE LBRACE RBRACE",
              "(If a (Block (If b (Block))) (Block))");
    checkStmt("else belongs to INNER if",
              "KW_IF LPAREN IDENT:a RPAREN LBRACE KW_IF LPAREN IDENT:b RPAREN LBRACE RBRACE "
              "KW_ELSE LBRACE RBRACE RBRACE",
              "(If a (Block (If b (Block) (Block))))");
    checkStmt("two ifs in a row (no else)",
              "KW_IF LPAREN IDENT:a RPAREN LBRACE RBRACE KW_IF LPAREN IDENT:b RPAREN LBRACE RBRACE",
              "(If a (Block)) (If b (Block))");

    // ---- V8/V9: unbraced bodies are legal; else binds to the NEAREST if ----
    checkStmt("if without braces",
              "KW_IF LPAREN IDENT:a RPAREN IDENT:x ASSIGN INT_LITERAL:1 SEMICOLON",
              "(If a (Assign x 1))");
    checkStmt("if else without braces",
              "KW_IF LPAREN IDENT:a RPAREN IDENT:x ASSIGN INT_LITERAL:1 SEMICOLON "
              "KW_ELSE IDENT:x ASSIGN INT_LITERAL:2 SEMICOLON",
              "(If a (Assign x 1) (Assign x 2))");
    checkStmt("mixed: braced then, unbraced else",
              "KW_IF LPAREN IDENT:a RPAREN LBRACE RBRACE KW_ELSE IDENT:x ASSIGN INT_LITERAL:1 SEMICOLON",
              "(If a (Block) (Assign x 1))");
    checkStmt("DANGLING ELSE: else goes to the inner if",
              "KW_IF LPAREN IDENT:a RPAREN KW_IF LPAREN IDENT:b RPAREN "
              "IDENT:x ASSIGN INT_LITERAL:1 SEMICOLON KW_ELSE IDENT:y ASSIGN INT_LITERAL:2 SEMICOLON",
              "(If a (If b (Assign x 1) (Assign y 2)))");
    checkStmt("DANGLING ELSE: second else goes to the outer if",
              "KW_IF LPAREN IDENT:a RPAREN KW_IF LPAREN IDENT:b RPAREN "
              "IDENT:x ASSIGN INT_LITERAL:1 SEMICOLON KW_ELSE IDENT:y ASSIGN INT_LITERAL:2 SEMICOLON "
              "KW_ELSE IDENT:z ASSIGN INT_LITERAL:3 SEMICOLON",
              "(If a (If b (Assign x 1) (Assign y 2)) (Assign z 3))");
    checkStmt("DANGLING ELSE: braces force the else onto the outer if",
              "KW_IF LPAREN IDENT:a RPAREN LBRACE KW_IF LPAREN IDENT:b RPAREN "
              "IDENT:x ASSIGN INT_LITERAL:1 SEMICOLON RBRACE KW_ELSE IDENT:y ASSIGN INT_LITERAL:2 SEMICOLON",
              "(If a (Block (If b (Assign x 1))) (Assign y 2))");
    checkStmt("else if chain without braces",
              "KW_IF LPAREN IDENT:a RPAREN IDENT:x ASSIGN INT_LITERAL:1 SEMICOLON "
              "KW_ELSE KW_IF LPAREN IDENT:b RPAREN IDENT:x ASSIGN INT_LITERAL:2 SEMICOLON "
              "KW_ELSE IDENT:x ASSIGN INT_LITERAL:3 SEMICOLON",
              "(If a (Assign x 1) (If b (Assign x 2) (Assign x 3)))");
    checkStmt("declaration as if body (scope is a semantic matter)",
              "KW_IF LPAREN IDENT:c RPAREN KW_INT IDENT:x ASSIGN INT_LITERAL:1 SEMICOLON",
              "(If c (VarDecl int x 1))");
    checkStmt("if body is a while loop, then else",
              "KW_IF LPAREN IDENT:a RPAREN KW_WHILE LPAREN IDENT:b RPAREN LBRACE RBRACE KW_ELSE KW_BREAK SEMICOLON",
              "(If a (While b (Block)) (Break))");

    // ================= 6. loops =================
    checkStmt("while",
              "KW_WHILE LPAREN IDENT:x LT INT_LITERAL:10 RPAREN LBRACE IDENT:x INC SEMICOLON RBRACE",
              "(While (< x 10) (Block (ExprStmt (post++ x))))");
    checkStmt("for with declaration",
              "KW_FOR LPAREN KW_INT IDENT:i ASSIGN INT_LITERAL:0 SEMICOLON IDENT:i LT INT_LITERAL:5 SEMICOLON IDENT:i INC RPAREN LBRACE RBRACE",
              "(For (VarDecl int i 0) (< i 5) (post++ i) (Block))");
    checkStmt("for with assignments",
              "KW_FOR LPAREN IDENT:i ASSIGN INT_LITERAL:0 SEMICOLON IDENT:i LT INT_LITERAL:5 SEMICOLON IDENT:i ASSIGN IDENT:i PLUS INT_LITERAL:2 RPAREN LBRACE RBRACE",
              "(For (Assign i 0) (< i 5) (Assign i (+ i 2)) (Block))");
    checkStmt("for(;;)", "KW_FOR LPAREN SEMICOLON SEMICOLON RPAREN LBRACE RBRACE",
              "(For _ _ _ (Block))");
    checkStmt("for decl without init",
              "KW_FOR LPAREN KW_INT IDENT:i SEMICOLON SEMICOLON RPAREN LBRACE RBRACE",
              "(For (VarDecl int i) _ _ (Block))");
    checkStmt("nested loops",
              "KW_WHILE LPAREN KW_TRUE RPAREN LBRACE KW_WHILE LPAREN KW_FALSE RPAREN LBRACE KW_BREAK SEMICOLON RBRACE RBRACE",
              "(While true (Block (While false (Block (Break)))))");

    // ---- V9: while / for bodies are any Statement ----
    checkStmt("while without braces",
              "KW_WHILE LPAREN IDENT:x LT INT_LITERAL:3 RPAREN IDENT:x INC SEMICOLON",
              "(While (< x 3) (ExprStmt (post++ x)))");
    checkStmt("for without braces",
              "KW_FOR LPAREN KW_INT IDENT:i ASSIGN INT_LITERAL:0 SEMICOLON IDENT:i LT INT_LITERAL:3 SEMICOLON IDENT:i INC RPAREN "
              "IDENT:s ASSIGN IDENT:s PLUS IDENT:i SEMICOLON",
              "(For (VarDecl int i 0) (< i 3) (post++ i) (Assign s (+ s i)))");
    checkStmt("nested loops without braces",
              "KW_WHILE LPAREN IDENT:a RPAREN KW_WHILE LPAREN IDENT:b RPAREN IDENT:x INC SEMICOLON",
              "(While a (While b (ExprStmt (post++ x))))");
    checkStmt("declaration as loop body (scope is a semantic matter)",
              "KW_WHILE LPAREN IDENT:c RPAREN KW_INT IDENT:x ASSIGN INT_LITERAL:1 SEMICOLON",
              "(While c (VarDecl int x 1))");
    checkStmt("if whose then-part is an unbraced while, then else",
              "KW_IF LPAREN IDENT:a RPAREN KW_WHILE LPAREN IDENT:b RPAREN IDENT:x INC SEMICOLON "
              "KW_ELSE IDENT:y ASSIGN INT_LITERAL:1 SEMICOLON",
              "(If a (While b (ExprStmt (post++ x))) (Assign y 1))");
    checkStmt("DANGLING ELSE THROUGH A WHILE: else goes to the inner if",
              "KW_IF LPAREN IDENT:a RPAREN KW_WHILE LPAREN IDENT:b RPAREN KW_IF LPAREN IDENT:c RPAREN "
              "IDENT:x ASSIGN INT_LITERAL:1 SEMICOLON KW_ELSE IDENT:y ASSIGN INT_LITERAL:2 SEMICOLON",
              "(If a (While b (If c (Assign x 1) (Assign y 2))))");
    checkStmt("DANGLING ELSE THROUGH A FOR: else goes to the inner if",
              "KW_IF LPAREN IDENT:a RPAREN KW_FOR LPAREN SEMICOLON SEMICOLON RPAREN KW_IF LPAREN IDENT:c RPAREN "
              "IDENT:x ASSIGN INT_LITERAL:1 SEMICOLON KW_ELSE IDENT:y ASSIGN INT_LITERAL:2 SEMICOLON",
              "(If a (For _ _ _ (If c (Assign x 1) (Assign y 2))))");
    checkStmt("DANGLING ELSE THROUGH A WHILE: second else goes to the outer if",
              "KW_IF LPAREN IDENT:a RPAREN KW_WHILE LPAREN IDENT:b RPAREN KW_IF LPAREN IDENT:c RPAREN "
              "IDENT:x ASSIGN INT_LITERAL:1 SEMICOLON KW_ELSE IDENT:y ASSIGN INT_LITERAL:2 SEMICOLON "
              "KW_ELSE IDENT:z ASSIGN INT_LITERAL:3 SEMICOLON",
              "(If a (While b (If c (Assign x 1) (Assign y 2))) (Assign z 3))");
    checkStmt("loop inside else without braces",
              "KW_IF LPAREN IDENT:a RPAREN LBRACE RBRACE KW_ELSE KW_WHILE LPAREN IDENT:b RPAREN IDENT:x INC SEMICOLON",
              "(If a (Block) (While b (ExprStmt (post++ x))))");

    // ---- V10: the for step is only i++ i-- ++i --i a[k]++ or an assignment ----
    checkStmt("for step: prefix ++",
              "KW_FOR LPAREN SEMICOLON SEMICOLON INC IDENT:i RPAREN LBRACE RBRACE",
              "(For _ _ (++pre i) (Block))");
    checkStmt("for step: prefix --",
              "KW_FOR LPAREN SEMICOLON SEMICOLON DEC IDENT:i RPAREN LBRACE RBRACE",
              "(For _ _ (--pre i) (Block))");
    checkStmt("for step: postfix --",
              "KW_FOR LPAREN SEMICOLON SEMICOLON IDENT:i DEC RPAREN LBRACE RBRACE",
              "(For _ _ (post-- i) (Block))");
    checkStmt("for step: array element postfix",
              "KW_FOR LPAREN SEMICOLON SEMICOLON IDENT:a LBRACK IDENT:k RBRACK INC RPAREN LBRACE RBRACE",
              "(For _ _ (post++ (Index a k)) (Block))");
    checkStmt("for step: array element prefix",
              "KW_FOR LPAREN SEMICOLON SEMICOLON INC IDENT:a LBRACK IDENT:k RBRACK RPAREN LBRACE RBRACE",
              "(For _ _ (++pre (Index a k)) (Block))");
    checkStmt("for step: array element assignment",
              "KW_FOR LPAREN SEMICOLON SEMICOLON IDENT:a LBRACK IDENT:k RBRACK ASSIGN IDENT:a LBRACK IDENT:k RBRACK STAR INT_LITERAL:2 RPAREN LBRACE RBRACE",
              "(For _ _ (Assign (Index a k) (* (Index a k) 2)) (Block))");
    checkStmt("for init: array element assignment",
              "KW_FOR LPAREN IDENT:a LBRACK INT_LITERAL:0 RBRACK ASSIGN INT_LITERAL:1 SEMICOLON SEMICOLON RPAREN LBRACE RBRACE",
              "(For (Assign (Index a 0) 1) _ _ (Block))");

    // ================= 7. accepted by the parser, rejected later by semantics =================
    checkStmt("x = \"a\" parses (semantic error later)",
              "IDENT:x ASSIGN STRING_LITERAL:\"a\" SEMICOLON", "(Assign x \"a\")");
    checkStmt("5++ parses (semantic error later)", "INT_LITERAL:5 INC SEMICOLON", "(ExprStmt (post++ 5))");
    checkStmt("++(a+b) parses (semantic error later)",
              "INC LPAREN IDENT:a PLUS IDENT:b RPAREN SEMICOLON", "(ExprStmt (++pre (+ a b)))");
    checkStmt("int a[3] = 5 parses (semantic error later)",
              "KW_INT IDENT:a LBRACK INT_LITERAL:3 RBRACK ASSIGN INT_LITERAL:5 SEMICOLON",
              "(VarDecl int[3] a 5)");
    checkStmt("int x = {1,2} parses (semantic error later)",
              "KW_INT IDENT:x ASSIGN LBRACE INT_LITERAL:1 COMMA INT_LITERAL:2 RBRACE SEMICOLON",
              "(VarDecl int x (init 1 2))");
    checkStmt("a < b < c parses (semantic error later)",
              "IDENT:r ASSIGN IDENT:a LT IDENT:b LT IDENT:c SEMICOLON",
              "(Assign r (< (< a b) c))");

    // ================= 8. SYNTAX errors: first error position =================
    // (statement tests give the column inside the body, top-level tests the absolute column)
    checkStmtError("5 = x  -> invalid assignment target (at '=')",
                   "INT_LITERAL:5 ASSIGN IDENT:x SEMICOLON", 2, "invalid assignment target");
    checkStmtError("a + b = 3 -> invalid assignment target",
                   "IDENT:a PLUS IDENT:b ASSIGN INT_LITERAL:3 SEMICOLON", 4, "invalid assignment target");
    checkStmtError("f(1) = 2 -> invalid assignment target",
                   "IDENT:f LPAREN INT_LITERAL:1 RPAREN ASSIGN INT_LITERAL:2 SEMICOLON", 5, "invalid assignment target");
    checkStmtError("(x) = 5 -> invalid assignment target",
                   "LPAREN IDENT:x RPAREN ASSIGN INT_LITERAL:5 SEMICOLON", 4, "invalid assignment target");
    checkStmtError("x++ = 1 -> invalid assignment target",
                   "IDENT:x INC ASSIGN INT_LITERAL:1 SEMICOLON", 3, "invalid assignment target");
    checkStmtError("i++ ++  -> syntax error at 2nd ++",
                   "IDENT:i INC INC SEMICOLON", 3);
    checkStmtError("missing ';' -> error at the '}' that follows",
                   "KW_INT IDENT:x ASSIGN INT_LITERAL:2", 5);
    checkStmtError("if with empty then-part (else right after ')')",
                   "KW_IF LPAREN IDENT:a RPAREN KW_ELSE", 5);
    checkStmtError("else without a matching if",
                   "KW_ELSE LBRACE RBRACE", 1);
    checkStmtError("if without parentheses",
                   "KW_IF IDENT:a LBRACE RBRACE", 2);
    checkStmtError("while without a body (error at the closing '}')",
                   "KW_WHILE LPAREN IDENT:x RPAREN", 5);
    checkStmtError("while followed directly by else",
                   "KW_WHILE LPAREN IDENT:x RPAREN KW_ELSE", 5);
    checkStmtError("for without a body (error at the closing '}')",
                   "KW_FOR LPAREN SEMICOLON SEMICOLON RPAREN", 6);
    checkStmtError("else with nothing after it (error at the closing '}')",
                   "KW_IF LPAREN IDENT:a RPAREN LBRACE RBRACE KW_ELSE", 8);
    checkStmtError("missing expression after '='",
                   "KW_INT IDENT:y ASSIGN SEMICOLON", 4);
    checkStmtError("for with two declarators",
                   "KW_FOR LPAREN KW_INT IDENT:i ASSIGN INT_LITERAL:0 COMMA IDENT:j SEMICOLON SEMICOLON RPAREN LBRACE RBRACE", 7);

    checkStmtError("for step: a number is not a step",
                   "KW_FOR LPAREN SEMICOLON SEMICOLON INT_LITERAL:42 RPAREN LBRACE RBRACE", 5, "loop step");
    checkStmtError("for step: a call is not a step",
                   "KW_FOR LPAREN SEMICOLON SEMICOLON IDENT:f LPAREN IDENT:i RPAREN RPAREN LBRACE RBRACE", 6);
    checkStmtError("for step: an arbitrary expression is not a step",
                   "KW_FOR LPAREN SEMICOLON SEMICOLON IDENT:i PLUS INT_LITERAL:1 RPAREN LBRACE RBRACE", 6);
    checkStmtError("for step: two postfix operators",
                   "KW_FOR LPAREN SEMICOLON SEMICOLON IDENT:i INC INC RPAREN LBRACE RBRACE", 7);
    checkStmtError("for step: prefix on a non-variable",
                   "KW_FOR LPAREN SEMICOLON SEMICOLON INC INT_LITERAL:3 RPAREN LBRACE RBRACE", 6);
    checkStmtError("for init: array declaration is not supported",
                   "KW_FOR LPAREN KW_INT IDENT:a LBRACK INT_LITERAL:3 RBRACK SEMICOLON SEMICOLON RPAREN LBRACE RBRACE", 5);

    checkProgramError("int a[] -> size is required", "KW_INT IDENT:a LBRACK RBRACK SEMICOLON", 4);
    checkProgramError("missing ']'", "KW_INT IDENT:a LBRACK INT_LITERAL:3 SEMICOLON", 5);
    checkProgramError("2-D array", "KW_INT IDENT:a LBRACK INT_LITERAL:2 RBRACK LBRACK INT_LITERAL:3 RBRACK SEMICOLON", 6);
    checkProgramError("empty initializer list",
                      "KW_INT IDENT:a LBRACK INT_LITERAL:3 RBRACK ASSIGN LBRACE RBRACE SEMICOLON", 8);
    checkProgramError("trailing comma in initializer list",
                      "KW_INT IDENT:a LBRACK INT_LITERAL:3 RBRACK ASSIGN LBRACE INT_LITERAL:1 COMMA INT_LITERAL:2 COMMA RBRACE SEMICOLON", 12);
    checkProgramError("statement at file level", "IDENT:start LPAREN RPAREN SEMICOLON", 1);
    checkProgramError("void variable", "KW_VOID IDENT:x SEMICOLON", 3);
    checkProgramError("final without initializer", "KW_FINAL KW_INT IDENT:x SEMICOLON", 4);
    checkProgramError("final array", "KW_FINAL KW_INT IDENT:a LBRACK INT_LITERAL:3 RBRACK ASSIGN LBRACE INT_LITERAL:1 RBRACE SEMICOLON", 4);
    checkProgramError("void parameter", "KW_VOID IDENT:f LPAREN KW_VOID IDENT:x RPAREN LBRACE RBRACE", 4);

    // ================= 9. error recovery: two errors in ONE run =================
    {
        // body: "5 = x ;  int y = ;"   (2nd statement is broken too)
        std::string body = "INT_LITERAL:5 ASSIGN IDENT:x SEMICOLON KW_INT IDENT:y ASSIGN SEMICOLON";
        Result r = run(toks(kWrapHead + body + " RBRACE"));
        bool ok = r.errors.size() == 2 &&
                  r.errors[0].column == kOffset + 2 &&
                  r.errors[1].column == kOffset + 8;
        std::ostringstream d;
        d << "      expected 2 errors at columns " << kOffset + 2 << " and " << kOffset + 8 << "\n";
        for (auto& e : r.errors) d << "      actual  : " << e.line << ":" << e.column << " " << e.message << "\n";
        report(ok, "recovery: two errors reported in one run", d.str());
    }
    {
        // after an error inside a function the parser must still reach the next function
        std::string spec = "KW_VOID IDENT:f LPAREN RPAREN LBRACE KW_INT IDENT:x ASSIGN SEMICOLON RBRACE "
                           "KW_VOID IDENT:g LPAREN RPAREN LBRACE INT_LITERAL:5 ASSIGN IDENT:x SEMICOLON RBRACE";
        Result r = run(toks(spec));
        bool ok = r.errors.size() == 2;
        std::ostringstream d;
        d << "      expected 2 errors (one per function), got " << r.errors.size() << "\n";
        for (auto& e : r.errors) d << "      actual  : " << e.line << ":" << e.column << " " << e.message << "\n";
        report(ok, "recovery: continues with next function", d.str());
    }
    {
        // no cascading: ONE bad statement must not produce a flood of errors
        Result r = run(toks(kWrapHead + "KW_INT IDENT:y ASSIGN SEMICOLON KW_PRINT IDENT:y SEMICOLON RBRACE"));
        bool ok = r.errors.size() == 1;
        std::ostringstream d;
        d << "      expected exactly 1 error, got " << r.errors.size() << "\n";
        report(ok, "recovery: no cascading errors", d.str());
    }

    std::cout << "\n" << g_pass << " passed, " << g_fail << " failed\n";
    return g_fail == 0 ? 0 : 1;
}
