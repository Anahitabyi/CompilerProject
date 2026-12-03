// ast.hpp - MiniC abstract syntax tree (Person 2).
// Every node keeps line/column. Expr nodes have two slots that Person 3
// (semantic analysis) fills in: annotatedType and symbol.
#pragma once
#include <memory>
#include <string>
#include <vector>

namespace minic {

enum class TypeKind { Int, Bool, Void };

inline const char* typeName(TypeKind t) {
    switch (t) {
        case TypeKind::Int:  return "int";
        case TypeKind::Bool: return "bool";
        case TypeKind::Void: return "void";
    }
    return "?";
}

enum class NodeKind {
    Program, VarDecl, ConstDecl, FunctionDecl, Param, Block,
    AssignStmt, ExprStmt, IfStmt, WhileStmt, ForStmt,
    ReturnStmt, PrintStmt, BreakStmt, ContinueStmt,
    Literal, Identifier, ArrayAccess, CallExpr, UnaryExpr, BinaryExpr
};

struct Node {
    NodeKind kind;
    int line = 0;
    int column = 0;
    explicit Node(NodeKind k) : kind(k) {}
    virtual ~Node() = default;
};

struct Expr : Node {
    std::string annotatedType;      // filled by semantic analysis ("int", "bool", ...)
    const void* symbol = nullptr;   // filled by semantic analysis (definition of an identifier)
    using Node::Node;
};
struct Stmt : Node { using Node::Node; };

using ExprPtr = std::unique_ptr<Expr>;
using StmtPtr = std::unique_ptr<Stmt>;

// ---------------- expressions ----------------
struct Literal : Expr {
    enum class Kind { Int, Bool, String } litKind = Kind::Int;
    std::string text;               // lexeme (strings keep their quotes)
    Literal() : Expr(NodeKind::Literal) {}
};
struct Identifier : Expr {
    std::string name;
    Identifier() : Expr(NodeKind::Identifier) {}
};
struct ArrayAccess : Expr {
    std::string name;
    ExprPtr index;
    ArrayAccess() : Expr(NodeKind::ArrayAccess) {}
};
struct CallExpr : Expr {
    std::string name;
    std::vector<ExprPtr> args;
    CallExpr() : Expr(NodeKind::CallExpr) {}
};
enum class UnaryOp { Neg, Not, PreInc, PreDec, PostInc, PostDec };
struct UnaryExpr : Expr {
    UnaryOp op = UnaryOp::Neg;
    ExprPtr operand;
    UnaryExpr() : Expr(NodeKind::UnaryExpr) {}
};
struct BinaryExpr : Expr {
    std::string op;                 // "+", "-", "*", "/", "%", "<", "<=", ">", ">=", "==", "!=", "and", "or"
    ExprPtr left, right;
    BinaryExpr() : Expr(NodeKind::BinaryExpr) {}
};

// ---------------- statements / declarations ----------------
struct Block : Stmt {
    std::vector<StmtPtr> stmts;
    Block() : Stmt(NodeKind::Block) {}
};
struct VarDecl : Stmt {
    TypeKind type = TypeKind::Int;
    std::string name;
    bool isArray = false;
    long long arraySize = 0;
    ExprPtr init;                       // scalar initializer (may be null)
    bool hasInitList = false;           // "= { e1, e2, ... }"
    std::vector<ExprPtr> initList;
    VarDecl() : Stmt(NodeKind::VarDecl) {}
};
struct ConstDecl : Stmt {
    TypeKind type = TypeKind::Int;
    std::string name;
    ExprPtr init;
    ConstDecl() : Stmt(NodeKind::ConstDecl) {}
};
struct Param : Node {
    TypeKind type = TypeKind::Int;
    std::string name;
    Param() : Node(NodeKind::Param) {}
};
struct FunctionDecl : Node {
    TypeKind returnType = TypeKind::Void;
    std::string name;
    std::vector<std::unique_ptr<Param>> params;
    std::unique_ptr<Block> body;
    FunctionDecl() : Node(NodeKind::FunctionDecl) {}
};
struct AssignStmt : Stmt {
    ExprPtr target;                     // Identifier or ArrayAccess
    ExprPtr value;
    AssignStmt() : Stmt(NodeKind::AssignStmt) {}
};
struct ExprStmt : Stmt {
    ExprPtr expr;
    ExprStmt() : Stmt(NodeKind::ExprStmt) {}
};
struct IfStmt : Stmt {
    ExprPtr cond;
    StmtPtr thenBranch;                 // any Statement (V8)
    StmtPtr elseBranch;                 // null, or any Statement ("else if" = IfStmt)
    IfStmt() : Stmt(NodeKind::IfStmt) {}
};
struct WhileStmt : Stmt {
    ExprPtr cond;
    StmtPtr body;                       // any Statement (V9); a Block only if written with braces
    WhileStmt() : Stmt(NodeKind::WhileStmt) {}
};
struct ForStmt : Stmt {
    StmtPtr init;                       // VarDecl, AssignStmt or null
    ExprPtr cond;                       // may be null
    StmtPtr post;                       // AssignStmt, ExprStmt or null
    StmtPtr body;                       // any Statement (V9)
    ForStmt() : Stmt(NodeKind::ForStmt) {}
};
struct ReturnStmt : Stmt {
    ExprPtr value;                      // may be null
    ReturnStmt() : Stmt(NodeKind::ReturnStmt) {}
};
struct PrintStmt : Stmt {
    ExprPtr expr;
    PrintStmt() : Stmt(NodeKind::PrintStmt) {}
};
struct BreakStmt : Stmt { BreakStmt() : Stmt(NodeKind::BreakStmt) {} };
struct ContinueStmt : Stmt { ContinueStmt() : Stmt(NodeKind::ContinueStmt) {} };

struct Program : Node {
    std::vector<std::unique_ptr<Node>> decls;   // VarDecl, ConstDecl, FunctionDecl
    Program() : Node(NodeKind::Program) {}
};

}  // namespace minic
