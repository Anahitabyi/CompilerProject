#include "minic/ast.hpp"

namespace minic {

// ---------- names ----------
const char* typeName(TypeKind t) {
    switch (t) {
        case TypeKind::Int: return "int";
        case TypeKind::Bool: return "bool";
        case TypeKind::Void: return "void";
        case TypeKind::String: return "string";
        default: return "?";
    }
}

const char* unaryOpName(UnaryOp op) {
    switch (op) {
        case UnaryOp::Neg: return "neg";
        case UnaryOp::Not: return "not";
        case UnaryOp::PreInc: return "preinc";
        case UnaryOp::PreDec: return "predec";
        case UnaryOp::PostInc: return "postinc";
        case UnaryOp::PostDec: return "postdec";
    }
    return "?";
}

const char* binaryOpName(BinaryOp op) {
    switch (op) {
        case BinaryOp::Or: return "or";
        case BinaryOp::And: return "and";
        case BinaryOp::Eq: return "==";
        case BinaryOp::Ne: return "!=";
        case BinaryOp::Lt: return "<";
        case BinaryOp::Le: return "<=";
        case BinaryOp::Gt: return ">";
        case BinaryOp::Ge: return ">=";
        case BinaryOp::Add: return "+";
        case BinaryOp::Sub: return "-";
        case BinaryOp::Mul: return "*";
        case BinaryOp::Div: return "/";
        case BinaryOp::Mod: return "%";
    }
    return "?";
}

// ---------- Literal factories ----------
std::unique_ptr<Literal> Literal::Int(int l, int c, int v) {
    auto n = std::make_unique<Literal>(l, c, LiteralKind::Int);
    n->intValue = v;
    return n;
}
std::unique_ptr<Literal> Literal::Bool(int l, int c, bool v) {
    auto n = std::make_unique<Literal>(l, c, LiteralKind::Bool);
    n->boolValue = v;
    return n;
}
std::unique_ptr<Literal> Literal::String(int l, int c, std::string s) {
    auto n = std::make_unique<Literal>(l, c, LiteralKind::String);
    n->text = std::move(s);
    return n;
}

// ---------- labels ----------
std::string Literal::label() const {
    switch (litKind) {
        case LiteralKind::Int: return "Literal int " + std::to_string(intValue);
        case LiteralKind::Bool: return std::string("Literal bool ") + (boolValue ? "true" : "false");
        case LiteralKind::String: return "Literal string \"" + text + "\"";
    }
    return "Literal";
}
std::string Identifier::label() const { return "Identifier " + name; }
std::string InitList::label() const { return "InitList"; }
std::string UnaryExpr::label() const { return std::string("UnaryExpr ") + unaryOpName(op); }
std::string BinaryExpr::label() const { return std::string("BinaryExpr ") + binaryOpName(op); }
std::string CallExpr::label() const { return "CallExpr " + callee; }
std::string ArrayAccess::label() const { return "ArrayAccess " + name; }
std::string VarDecl::label() const {
    std::string s = std::string("VarDecl ") + typeName(declType) + " " + name;
    if (isArray) s += "[" + std::to_string(arraySize) + "]";
    return s;
}

// ---------- children ----------
std::vector<const Node*> InitList::children() const {
    std::vector<const Node*> v;
    for (const auto& e : elements) v.push_back(e.get());
    return v;
}
std::vector<const Node*> UnaryExpr::children() const { return {operand.get()}; }
std::vector<const Node*> BinaryExpr::children() const { return {lhs.get(), rhs.get()}; }
std::vector<const Node*> CallExpr::children() const {
    std::vector<const Node*> v;
    for (const auto& a : args) v.push_back(a.get());
    return v;
}
std::vector<const Node*> ArrayAccess::children() const { return {index.get()}; }
std::vector<const Node*> VarDecl::children() const {
    std::vector<const Node*> v;
    if (init) v.push_back(init.get());
    return v;
}
std::vector<const Node*> Program::children() const {
    std::vector<const Node*> v;
    for (const auto& d : decls) v.push_back(d.get());
    return v;
}

// ---------- dump ----------
namespace {

std::string nodeText(const Node& n, const DumpOptions& o) {
    std::string s = n.label();
    if (o.positions) s += " @" + std::to_string(n.line) + ":" + std::to_string(n.column);
    if (o.types) {
        const auto* e = dynamic_cast<const Expr*>(&n);
        if (e != nullptr && e->type != TypeKind::Unknown) s += std::string(" :") + typeName(e->type);
    }
    return s;
}

void compact(const Node& n, const DumpOptions& o, std::string& out) {
    out += '(';
    out += nodeText(n, o);
    for (const Node* c : n.children()) {
        out += ' ';
        compact(*c, o, out);
    }
    out += ')';
}

void tree(const Node& n, const DumpOptions& o, const std::string& prefix, bool last, bool root,
          std::string& out) {
    std::string childPrefix;
    if (root) {
        out += nodeText(n, o) + "\n";
    } else {
        out += prefix + (last ? "`-- " : "|-- ") + nodeText(n, o) + "\n";
        childPrefix = prefix + (last ? "    " : "|   ");
    }
    auto kids = n.children();
    for (std::size_t i = 0; i < kids.size(); ++i)
        tree(*kids[i], o, childPrefix, i + 1 == kids.size(), false, out);
}

}  // namespace

std::string dump(const Node& node, const DumpOptions& opts) {
    std::string out;
    compact(node, opts, out);
    return out;
}

std::string dumpTree(const Node& node, const DumpOptions& opts) {
    std::string out;
    tree(node, opts, "", true, true, out);
    return out;
}

}  // namespace minic
