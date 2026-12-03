#include "minic/semantic.hpp"
#include <stdexcept>

namespace minic {

const char* const SemanticAnalyzer::kError = "error";

std::string SemanticError::format() const {
    return "Semantic error at " + std::to_string(line) + ":" + std::to_string(column) + ": " + message;
}

void SemanticAnalyzer::report(const Node& at, const std::string& msg) {
    errors_.push_back({at.line, at.column, msg});
}

static bool isLValue(const Expr& e) {
    return e.kind == NodeKind::Identifier || e.kind == NodeKind::ArrayAccess;
}

// ---------------------------------------------------------------- روز ۳: نوع عبارت
std::string SemanticAnalyzer::typeOf(Expr& e) {
    std::string result = kError;
    switch (e.kind) {
    case NodeKind::Literal: {
        auto& l = static_cast<Literal&>(e);
        if (l.litKind == Literal::Kind::Bool) result = "bool";
        else if (l.litKind == Literal::Kind::String) result = "string";
        else {
            // int را ۳۲ بیتی علامت‌دار در نظر می‌گیریم (حداکثر 2147483647؛ منفی با Neg ساخته می‌شود)
            try {
                long long v = std::stoll(l.text);
                if (v > 2147483647LL) report(e, "integer literal too large");
                else result = "int";
            } catch (const std::exception&) {
                report(e, "integer literal too large");
            }
        }
        break;
    }
    case NodeKind::Identifier: {
        auto& id = static_cast<Identifier&>(e);
        Symbol* s = table_.lookup(id.name);
        if (!s) { report(e, "use of undeclared identifier '" + id.name + "'"); break; }
        id.symbol = s;
        if (s->isFunction()) report(e, "'" + id.name + "' is a function, not a variable");
        else if (s->isArray) report(e, "array '" + id.name + "' used without an index");
        else result = s->type;
        break;
    }
    case NodeKind::ArrayAccess: {
        auto& a = static_cast<ArrayAccess&>(e);
        std::string it = typeOf(*a.index);
        Symbol* s = table_.lookup(a.name);
        if (!s) { report(e, "use of undeclared identifier '" + a.name + "'"); break; }
        a.symbol = s;
        if (!s->isArray) { report(e, "'" + a.name + "' is not an array"); break; }
        if (it != "int" && it != kError)
            report(*a.index, "array index must be 'int', got '" + it + "'");
        result = s->type;
        break;
    }
    case NodeKind::CallExpr: {
        auto& c = static_cast<CallExpr&>(e);
        for (auto& arg : c.args) typeOf(*arg);
        Symbol* s = table_.lookup(c.name);
        if (!s) { report(e, "call to undeclared function '" + c.name + "'"); break; }
        c.symbol = s;
        if (!s->isFunction()) { report(e, "'" + c.name + "' is not a function"); break; }
        // TODO (روز ۹): بررسی تعداد و نوع آرگومان‌ها
        result = s->type;
        break;
    }
    case NodeKind::UnaryExpr:  result = typeOfUnary(static_cast<UnaryExpr&>(e)); break;
    case NodeKind::BinaryExpr: result = typeOfBinary(static_cast<BinaryExpr&>(e)); break;
    default: break;
    }
    e.annotatedType = result;
    return result;
}

std::string SemanticAnalyzer::typeOfUnary(UnaryExpr& e) {
    std::string t = typeOf(*e.operand);
    switch (e.op) {
    case UnaryOp::Neg:
        if (t == kError) return kError;
        if (t != "int") { report(e, "operator '-' requires 'int' operand, got '" + t + "'"); return kError; }
        return "int";
    case UnaryOp::Not:
        if (t == kError) return kError;
        if (t != "bool") { report(e, "operator 'not' requires 'bool' operand, got '" + t + "'"); return kError; }
        return "bool";
    default: {
        bool inc = (e.op == UnaryOp::PreInc || e.op == UnaryOp::PostInc);
        std::string op = inc ? "++" : "--";
        if (!isLValue(*e.operand)) { report(e, "operand of '" + op + "' must be a variable"); return kError; }
        if (t == kError) return kError;
        if (!checkAssignable(*e.operand)) return kError;
        if (t != "int") { report(e, "operator '" + op + "' requires 'int' operand, got '" + t + "'"); return kError; }
        return "int";
    }
    }
}

std::string SemanticAnalyzer::typeOfBinary(BinaryExpr& e) {
    std::string l = typeOf(*e.left);
    std::string r = typeOf(*e.right);
    if (l == kError || r == kError) return kError;   // هر دو طرف تحلیل شدند؛ خطای زنجیره‌ای نمی‌دهیم
    const std::string& op = e.op;
    auto bad = [&](const char* need) {
        report(e, "operator '" + op + "' requires " + need + " operands, got '" + l + "' and '" + r + "'");
        return std::string(kError);
    };
    if (op == "+" || op == "-" || op == "*" || op == "/" || op == "%")
        return (l == "int" && r == "int") ? "int" : bad("'int'");
    if (op == "<" || op == "<=" || op == ">" || op == ">=")
        return (l == "int" && r == "int") ? "bool" : bad("'int'");
    if (op == "==" || op == "!=") {
        if (l == r && (l == "int" || l == "bool")) return "bool";
        report(e, "operator '" + op + "' requires operands of the same type ('int' or 'bool'), got '" + l + "' and '" + r + "'");
        return kError;
    }
    if (op == "and" || op == "or")
        return (l == "bool" && r == "bool") ? "bool" : bad("'bool'");
    report(e, "unknown operator '" + op + "'");
    return kError;
}

// ---------------------------------------------------------------- کمکی‌ها
// هدف انتساب (یا ++/--) باید lvalue غیر final باشد؛ باید بعد از typeOf(target) صدا زده شود.
bool SemanticAnalyzer::checkAssignable(const Expr& target) {
    if (!isLValue(target)) return false;
    auto* s = static_cast<const Symbol*>(target.symbol);
    if (!s) return false;
    if (s->isFinal()) {
        report(target, "cannot assign to constant '" + s->name + "'");
        return false;
    }
    return true;
}

void SemanticAnalyzer::checkAssignTypes(const std::string& to, const std::string& from, const Node& at) {
    if (to == kError || from == kError || to == from) return;
    report(at, "cannot assign '" + from + "' to '" + to + "'");
}

void SemanticAnalyzer::declareSymbol(const Node& at, const std::string& name, const std::string& type,
                                     SymbolKind kind, bool isArray, long long size, bool hasInit) {
    Symbol s;
    s.name = name; s.type = type; s.kind = kind;
    s.line = at.line; s.column = at.column;
    s.isArray = isArray; s.arraySize = size; s.hasInit = hasInit;
    const Symbol* prev = nullptr;
    if (!table_.declare(s, &prev))
        report(at, "redefinition of '" + name + "' (previously declared at " +
                   std::to_string(prev->line) + ":" + std::to_string(prev->column) + ")");
}

// مقدار اولیهٔ سراسری باید عبارت ثابت باشد: لیترال و عملگرها روی لیترال
static bool isConstExpr(const Expr& e) {
    switch (e.kind) {
    case NodeKind::Literal: return true;
    case NodeKind::UnaryExpr: {
        auto& u = static_cast<const UnaryExpr&>(e);
        return (u.op == UnaryOp::Neg || u.op == UnaryOp::Not) && isConstExpr(*u.operand);
    }
    case NodeKind::BinaryExpr: {
        auto& b = static_cast<const BinaryExpr&>(e);
        return isConstExpr(*b.left) && isConstExpr(*b.right);
    }
    default: return false;
    }
}

void SemanticAnalyzer::checkGlobalConst(const Expr& e, const std::string& name) {
    if (table_.depth() == 0 && !isConstExpr(e))
        report(e, "initializer of global '" + name + "' must be a constant expression");
}

// ---------------------------------------------------------------- روز ۴: تعریف و انتساب
void SemanticAnalyzer::analyzeVarDecl(VarDecl& d) {
    std::string declType = typeName(d.type);
    if (d.type == TypeKind::Void)
        report(d, "variable '" + d.name + "' cannot have type 'void'");
    if (d.isArray && d.arraySize <= 0)
        report(d, "size of array '" + d.name + "' must be greater than zero");

    if (d.hasInitList) {
        if (!d.isArray)
            report(d, "initializer list for non-array variable '" + d.name + "'");
        else if (static_cast<long long>(d.initList.size()) > d.arraySize)
            report(d, "too many initializers for array '" + d.name + "' (size " +
                      std::to_string(d.arraySize) + ", got " + std::to_string(d.initList.size()) + ")");
        for (auto& e : d.initList) {
            checkAssignTypes(declType, typeOf(*e), *e);
            checkGlobalConst(*e, d.name);
        }
    } else if (d.init) {
        std::string t = typeOf(*d.init);
        if (d.isArray) report(*d.init, "array '" + d.name + "' cannot be initialized with a scalar value");
        else checkAssignTypes(declType, t, *d.init);
        checkGlobalConst(*d.init, d.name);
    }
    // مقدار اولیه قبل از ثبت نام تحلیل شد، پس `int x = x;` خطای تعریف‌نشده می‌دهد
    declareSymbol(d, d.name, declType, SymbolKind::Variable, d.isArray, d.arraySize,
                  d.init != nullptr || d.hasInitList);
}

void SemanticAnalyzer::analyzeConstDecl(ConstDecl& d) {
    std::string declType = typeName(d.type);
    if (d.type == TypeKind::Void)
        report(d, "constant '" + d.name + "' cannot have type 'void'");
    if (d.init) {
        checkAssignTypes(declType, typeOf(*d.init), *d.init);
        checkGlobalConst(*d.init, d.name);
    }
    declareSymbol(d, d.name, declType, SymbolKind::Constant, false, 0, true);
}

void SemanticAnalyzer::analyzeAssign(AssignStmt& s) {
    std::string tt = typeOf(*s.target);
    std::string vt = typeOf(*s.value);
    if (!isLValue(*s.target)) { report(s, "invalid assignment target"); return; }
    if (tt == kError) return;
    if (!checkAssignable(*s.target)) return;
    checkAssignTypes(tt, vt, *s.value);
}

void SemanticAnalyzer::analyzeNode(Node& n) {
    switch (n.kind) {
    case NodeKind::VarDecl:    analyzeVarDecl(static_cast<VarDecl&>(n)); break;
    case NodeKind::ConstDecl:  analyzeConstDecl(static_cast<ConstDecl&>(n)); break;
    case NodeKind::AssignStmt: analyzeAssign(static_cast<AssignStmt&>(n)); break;
    case NodeKind::ExprStmt:   typeOf(*static_cast<ExprStmt&>(n).expr); break;
    case NodeKind::PrintStmt:  typeOf(*static_cast<PrintStmt&>(n).expr); break;
    case NodeKind::Block: {
        table_.pushScope();
        for (auto& st : static_cast<Block&>(n).stmts) analyzeNode(*st);
        table_.popScope();
        break;
    }
    // TODO: روز ۶ (if/while)، روز ۷ (for/break/continue)، روز ۹ (تابع/return)
    default: break;
    }
}

bool SemanticAnalyzer::analyze(Program& p) {
    for (auto& d : p.decls) analyzeNode(*d);
    return errors_.empty();
}

} // namespace minic