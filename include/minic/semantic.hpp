#pragma once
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
    std::string typeOf(Expr& e);
    void analyzeNode(Node& n);
    bool analyze(Program& p);
    const std::vector<SemanticError>& errors() const { return errors_; }
    SymbolTable& symbols() { return table_; }
private:
    static const char* const kError;
    void report(const Node& at, const std::string& msg);
    bool checkAssignable(const Expr& target);
    void checkAssignTypes(const std::string& to, const std::string& from, const Node& at);
    void declareSymbol(const Node& at, const std::string& name, const std::string& type,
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
    void analyzeBody(Stmt& body);                
    void checkCondition(Expr& cond, const char* what);

    SymbolTable table_;
    const Symbol* currentFunction_ = nullptr;
    int loopDepth_ = 0;                          
    std::vector<SemanticError> errors_;
};
} // namespace minic