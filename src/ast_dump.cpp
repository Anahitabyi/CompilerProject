#include <string>

#include "minic/parser.hpp"
#include "minic/symbol.hpp"

namespace minic {
namespace {
std::string defTag(const Expr& e) {
    const auto* s = static_cast<const Symbol*>(e.symbol);
    if (!s) return "";
    return "@" + std::to_string(s->line) + ":" + std::to_string(s->column);
}

std::string d(const Node& n);
std::string dumpNode(const Node& n);

const char* unaryName(UnaryOp op) {
    switch (op) {
        case UnaryOp::Neg:     return "neg";
        case UnaryOp::Not:     return "not";
        case UnaryOp::PreInc:  return "++pre";
        case UnaryOp::PreDec:  return "--pre";
        case UnaryOp::PostInc: return "post++";
        case UnaryOp::PostDec: return "post--";
    }
    return "?";
}

// for-init / for-post: nothing -> "_", ExprStmt -> just the expression
std::string forPart(const Stmt* s) {
    if (!s) return "_";
    if (s->kind == NodeKind::ExprStmt) return d(*static_cast<const ExprStmt*>(s)->expr);
    return d(*s);
}

// d(): text of a node plus ":type" for expressions annotated by semantic analysis.
std::string d(const Node& n) {
    std::string text = dumpNode(n);
    if (const auto* expr = dynamic_cast<const Expr*>(&n)) {
        if (!expr->annotatedType.empty()) text += ":" + expr->annotatedType;
        if (n.kind == NodeKind::Identifier) text += defTag(*expr);   // x:int@2:5
    }
    return text;
}

// dumpNode(): text of one node; children are printed through d() so each gets its own label.
std::string dumpNode(const Node& n) {
    switch (n.kind) {
        case NodeKind::Program: {
            auto& p = static_cast<const Program&>(n);
            std::string s = "(Program";
            for (auto& x : p.decls) s += " " + d(*x);
            return s + ")";
        }
        case NodeKind::VarDecl: {
            auto& v = static_cast<const VarDecl&>(n);
            std::string s = std::string("(VarDecl ") + typeName(v.type);
            if (v.isArray) s += "[" + std::to_string(v.arraySize) + "]";
            s += " " + v.name;
            if (v.hasInitList) {
                s += " (init";
                for (auto& e : v.initList) s += " " + d(*e);
                s += ")";
            } else if (v.init) {
                s += " " + d(*v.init);
            }
            return s + ")";
        }
        case NodeKind::ConstDecl: {
            auto& c = static_cast<const ConstDecl&>(n);
            return std::string("(ConstDecl ") + typeName(c.type) + " " + c.name + " " + d(*c.init) + ")";
        }
        case NodeKind::Param: {
            auto& p = static_cast<const Param&>(n);
            return std::string("(") + typeName(p.type) + " " + p.name + ")";
        }
        case NodeKind::FunctionDecl: {
            auto& f = static_cast<const FunctionDecl&>(n);
            std::string s = std::string("(Func ") + typeName(f.returnType) + " " + f.name + " (params";
            for (auto& p : f.params) s += " " + d(*p);
            return s + ") " + d(*f.body) + ")";
        }
        case NodeKind::Block: {
            auto& b = static_cast<const Block&>(n);
            std::string s = "(Block";
            for (auto& x : b.stmts) s += " " + d(*x);
            return s + ")";
        }
        case NodeKind::AssignStmt: {
            auto& a = static_cast<const AssignStmt&>(n);
            return "(Assign " + d(*a.target) + " " + d(*a.value) + ")";
        }
        case NodeKind::ExprStmt:
            return "(ExprStmt " + d(*static_cast<const ExprStmt&>(n).expr) + ")";
        case NodeKind::IfStmt: {
            auto& i = static_cast<const IfStmt&>(n);
            std::string s = "(If " + d(*i.cond) + " " + d(*i.thenBranch);
            if (i.elseBranch) s += " " + d(*i.elseBranch);
            return s + ")";
        }
        case NodeKind::WhileStmt: {
            auto& w = static_cast<const WhileStmt&>(n);
            return "(While " + d(*w.cond) + " " + d(*w.body) + ")";
        }
        case NodeKind::ForStmt: {
            auto& f = static_cast<const ForStmt&>(n);
            return "(For " + forPart(f.init.get()) + " " + (f.cond ? d(*f.cond) : "_") + " " +
                   forPart(f.post.get()) + " " + d(*f.body) + ")";
        }
        case NodeKind::ReturnStmt: {
            auto& r = static_cast<const ReturnStmt&>(n);
            return r.value ? "(Return " + d(*r.value) + ")" : "(Return)";
        }
        case NodeKind::PrintStmt:
            return "(Print " + d(*static_cast<const PrintStmt&>(n).expr) + ")";
        case NodeKind::BreakStmt:    return "(Break)";
        case NodeKind::ContinueStmt: return "(Continue)";
        case NodeKind::Literal:      return static_cast<const Literal&>(n).text;
        case NodeKind::Identifier:   return static_cast<const Identifier&>(n).name;
        case NodeKind::ArrayAccess: {
            auto& a = static_cast<const ArrayAccess&>(n);
            return "(Index " + a.name + defTag(a) + " " + d(*a.index) + ")";
        }
        case NodeKind::CallExpr: {
            auto& c = static_cast<const CallExpr&>(n);
            std::string s = "(Call " + c.name + defTag(c);
            for (auto& a : c.args) s += " " + d(*a);
            return s + ")";
        }
        case NodeKind::UnaryExpr: {
            auto& u = static_cast<const UnaryExpr&>(n);
            return std::string("(") + unaryName(u.op) + " " + d(*u.operand) + ")";
        }
        case NodeKind::BinaryExpr: {
            auto& b = static_cast<const BinaryExpr&>(n);
            return "(" + b.op + " " + d(*b.left) + " " + d(*b.right) + ")";
        }
    }
    return "?";
}

}

std::string dump(const Node& node) { return d(node); }

}