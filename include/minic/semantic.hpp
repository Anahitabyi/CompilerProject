#pragma once
/*semantic.hpp - semantic analysis (Person 3)
The SemanticAnalyzer walks the AST produced by the parser and checks the
rules that the grammar cannot express: types, declarations before use,
scopes, function calls, return statements, break/continue, and so on.
While it walks, it fills in two fields on every expression node:
- annotatedType : the type of the expression ("int", "bool", "void")
- symbol : the declaration that an identifier / call refers to*/
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include "minic/ast.hpp"
#include "minic/symbol.hpp"
namespace minic {

// One semantic error with its position in the source file.
struct SemanticError {
    int line = 0;
    int column = 0;
    std::string message;
    std::string format() const;   // "Semantic error at <line>:<column>: <message>"
};

class SemanticAnalyzer {
public:
    /*Computes the type of an expression and stores it in expr.annotatedType
    (and the definition in expr.symbol for identifiers, array accesses and calls).
    Result: "int" | "bool" | "void" | "string", or "error" if the error was already reported.*/
    std::string typeOf(Expr& e);

    // Analyzes one node (declaration or statement).
    void analyzeNode(Node& n);

    // Analyzes the whole program; returns true if there were no errors.
    bool analyze(Program& p);

    // All errors found so far, in the order they were found.
    const std::vector<SemanticError>& errors() const { return errors_; }

    // The symbol table (e.g. to print it after the analysis).
    SymbolTable& symbols() { return table_; }

private:
    // Special "type" used after an error has been reported. It lets us stop reporting
    // the same mistake again in the enclosing expressions (no cascading errors).
    static const char* const kError;

    //small helpers:
    void report(const Node& at, const std::string& msg);          // record an error at a node
    bool checkAssignable(const Expr& target);                     // target must be a non-final variable
    void checkAssignTypes(const std::string& to, const std::string& from, const Node& at);
    Symbol* declareSymbol(const Node& at, const std::string& name, const std::string& type,
                          SymbolKind kind, bool isArray, long long size, bool hasInit);
    void checkGlobalConst(const Expr& e, const std::string& name);   // global initializers must be constant

    /*"used before declaration" support:
    When we enter a block (or a function body, or the whole program) we mark the names it
    declares as "pending". A pending name is removed as soon as its declaration has been
    analyzed. If a lookup fails but the name is still pending, the name WILL be declared
    later, so the right message is "used before declaration" (not "undeclared").*/
    void addPending(const Node& n);
    void removePending(const Node& n);
    bool isPending(const std::string& name) const;

    //expression typing:
    std::string typeOfUnary(UnaryExpr& e);
    std::string typeOfBinary(BinaryExpr& e);

    //declarations and statements:
    void analyzeVarDecl(VarDecl& d);
    void analyzeConstDecl(ConstDecl& d);
    void analyzeAssign(AssignStmt& s);
    void analyzeFunction(FunctionDecl& f);
    void analyzeFor(ForStmt& s);
    void analyzeReturn(ReturnStmt& s);
    void analyzePrint(PrintStmt& s);
    void analyzeBody(Stmt& body);                 // a brace-less body gets an implicit scope
    void checkCondition(Expr& cond, const char* what);   // if/while/for conditions must be bool
    SymbolTable table_;
    const Symbol* currentFunction_ = nullptr;     // used by the return check
    int loopDepth_ = 0;                           // used by break / continue
    std::vector<SemanticError> errors_;

    std::unordered_map<std::string, int> pendingNames_;   // name -> how many pending declarations use it
    std::unordered_set<const Node*> pendingNodes_;        // the declaration nodes that are pending
};
} // namespace minic