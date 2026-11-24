#pragma once
// MiniC AST 

#include <memory>
#include <string>
#include <vector>

namespace minic {

struct Symbol;  

enum class NodeKind { Program, VarDecl, Literal, Identifier, InitList,
                      UnaryExpr, BinaryExpr, CallExpr, ArrayAccess };
enum class TypeKind { Unknown, Int, Bool, Void, String };
enum class LiteralKind { Int, Bool, String };
enum class UnaryOp { Neg, Not, PreInc, PreDec, PostInc, PostDec };
enum class BinaryOp { Or, And, Eq, Ne, Lt, Le, Gt, Ge, Add, Sub, Mul, Div, Mod };

const char* typeName(TypeKind t);       // "int" "bool" "void" "string" "?"
const char* unaryOpName(UnaryOp op);    // "neg" "not" "preinc" "predec" "postinc" "postdec"
const char* binaryOpName(BinaryOp op);  // "+" "-" "*" "/" "%" "<" "<=" ">" ">=" "==" "!=" "and" "or"

struct Node {
    int line;
    int column;
    Node(int l, int c) : line(l), column(c) {}
    virtual ~Node() = default;
    Node(const Node&) = delete;
    Node& operator=(const Node&) = delete;

    virtual NodeKind kind() const = 0;
    virtual std::string label() const = 0;                  // e.g. "BinaryExpr +"
    virtual std::vector<const Node*> children() const = 0;  // in source order
};
using NodePtr = std::unique_ptr<Node>;

// Base of every expression.
struct Expr : Node {
    TypeKind type = TypeKind::Unknown;  // annotation: computed type
    using Node::Node;
};
using ExprPtr = std::unique_ptr<Expr>;

struct Literal : Expr {
    LiteralKind litKind;
    int intValue = 0;
    bool boolValue = false;
    std::string text;  // string contents WITHOUT the quotes
    Literal(int l, int c, LiteralKind k) : Expr(l, c), litKind(k) {}
    static std::unique_ptr<Literal> Int(int l, int c, int v);
    static std::unique_ptr<Literal> Bool(int l, int c, bool v);
    static std::unique_ptr<Literal> String(int l, int c, std::string s);
    NodeKind kind() const override { return NodeKind::Literal; }
    std::string label() const override;
    std::vector<const Node*> children() const override { return {}; }
};

struct Identifier : Expr {
    std::string name;
    Symbol* symbol = nullptr;  // annotation: the declaration this name refers to
    Identifier(int l, int c, std::string n) : Expr(l, c), name(std::move(n)) {}
    NodeKind kind() const override { return NodeKind::Identifier; }
    std::string label() const override;
    std::vector<const Node*> children() const override { return {}; }
};

// {e1, e2, ...}  -- only appears as the initializer of a declaration
struct InitList : Expr {
    std::vector<ExprPtr> elements;
    InitList(int l, int c) : Expr(l, c) {}
    NodeKind kind() const override { return NodeKind::InitList; }
    std::string label() const override;
    std::vector<const Node*> children() const override;
};

struct UnaryExpr : Expr {
    UnaryOp op;
    ExprPtr operand;
    UnaryExpr(int l, int c, UnaryOp o, ExprPtr e) : Expr(l, c), op(o), operand(std::move(e)) {}
    NodeKind kind() const override { return NodeKind::UnaryExpr; }
    std::string label() const override;
    std::vector<const Node*> children() const override;
};

struct BinaryExpr : Expr {
    BinaryOp op;
    ExprPtr lhs, rhs;
    BinaryExpr(int l, int c, BinaryOp o, ExprPtr a, ExprPtr b)
        : Expr(l, c), op(o), lhs(std::move(a)), rhs(std::move(b)) {}
    NodeKind kind() const override { return NodeKind::BinaryExpr; }
    std::string label() const override;
    std::vector<const Node*> children() const override;
};

struct CallExpr : Expr {
    std::string callee;
    std::vector<ExprPtr> args;
    Symbol* symbol = nullptr;  // annotation: the called function
    CallExpr(int l, int c, std::string n) : Expr(l, c), callee(std::move(n)) {}
    NodeKind kind() const override { return NodeKind::CallExpr; }
    std::string label() const override;
    std::vector<const Node*> children() const override;
};

struct ArrayAccess : Expr {
    std::string name;
    ExprPtr index;
    Symbol* symbol = nullptr;  // annotation: the array declaration
    ArrayAccess(int l, int c, std::string n, ExprPtr i)
        : Expr(l, c), name(std::move(n)), index(std::move(i)) {}
    NodeKind kind() const override { return NodeKind::ArrayAccess; }
    std::string label() const override;
    std::vector<const Node*> children() const override;
};

struct VarDecl : Node {
    TypeKind declType;          // Int or Bool
    std::string name;
    int nameLine, nameColumn;   // position of the identifier (for "redefinition" errors)
    bool isArray = false;
    int arraySize = 0;          // meaningful only if isArray
    ExprPtr init;               // nullptr, an expression, or an InitList
    Symbol* symbol = nullptr;   // annotation: the symbol created for this declaration
    VarDecl(int l, int c, TypeKind t, std::string n, int nl, int nc)
        : Node(l, c), declType(t), name(std::move(n)), nameLine(nl), nameColumn(nc) {}
    NodeKind kind() const override { return NodeKind::VarDecl; }
    std::string label() const override;
    std::vector<const Node*> children() const override;
};

struct Program : Node {
    std::vector<NodePtr> decls;  // VarDecl now; ConstDecl / FunctionDecl later
    explicit Program(int l = 1, int c = 1) : Node(l, c) {}
    NodeKind kind() const override { return NodeKind::Program; }
    std::string label() const override { return "Program"; }
    std::vector<const Node*> children() const override;
};

// ---- printing (used by tests, the demo and the report) ----
struct DumpOptions {
    bool positions = false;  // append " @line:col" to every node
    bool types = false;      // append " :type" to expressions whose type is known
};

// One-line S-expression:  (Program (VarDecl int x (Literal int 2)))
std::string dump(const Node& node, const DumpOptions& opts = {});

// Indented tree (ASCII only, safe for PowerShell):
//   Program
//   `-- VarDecl int x
//       `-- Literal int 2
std::string dumpTree(const Node& node, const DumpOptions& opts = {});

}  // namespace minic
