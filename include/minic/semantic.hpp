#pragma once
// Semantic analysis (Person 3): expression types, declarations, assignments, control flow, calls
#include <string>
#include <vector>
#include "minic/ast.hpp"
#include "minic/symbol.hpp"
namespace minic {
struct SemanticError {
    int line = 0;
    int column = 0;
    std::string message;
    std::string format() const;   // "Semantic error at <line>:<column>: <message>"
};
class SemanticAnalyzer {
public:
    // Computes the type of an expression and stores it in expr.annotatedType
    // (and the definition in expr.symbol for identifiers, array accesses and calls).
    // Result: "int" | "bool" | "void" | "string", or "error" if the error was already reported.
    std::string typeOf(Expr& e);
    // Analyzes one node (declaration or statement).
    void analyzeNode(Node& n);
    // Analyzes the whole program; returns true if there were no errors.
    bool analyze(Program& p);
    const std::vector<SemanticError>& errors() const { return errors_; }
    SymbolTable& symbols() { return table_; }
private:
    static const char* const kError;
    void report(const Node& at, const std::string& msg);
    bool checkAssignable(const Expr& target);
    void checkAssignTypes(const std::string& to, const std::string& from, const Node& at);
    Symbol* declareSymbol(const Node& at, const std::string& name, const std::string& type,
                          SymbolKind kind, bool isArray, long long size, bool hasInit);
    void checkGlobalConst(const Expr& e, const std::string& name);
    std::string typeOfUnary(UnaryExpr& e);
    std::string typeOfBinary(BinaryExpr& e);
    void analyzeVarDecl(VarDecl& d);
    void analyzeConstDecl(ConstDecl& d);
    void analyzeAssign(AssignStmt& s);
    void analyzeFunction(FunctionDecl& f);
    void analyzeFor(ForStmt& s);
    void analyzeReturn(ReturnStmt& s);
    void analyzePrint(PrintStmt& s);
    void analyzeBody(Stmt& body);                 // a brace-less body gets an implicit scope
    void checkCondition(Expr& cond, const char* what);
    SymbolTable table_;
    const Symbol* currentFunction_ = nullptr;     // used by the return check
    int loopDepth_ = 0;                           // used by break / continue
    std::vector<SemanticError> errors_;
};
} // namespace minic