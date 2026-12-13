#include "minic/semantic.hpp"
#include <optional>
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
std::string SemanticAnalyzer::typeOf(Expr& e) {
    std::string result = kError;
    switch (e.kind) {
    case NodeKind::Literal: {
        auto& l = static_cast<Literal&>(e);
        if (l.litKind == Literal::Kind::Bool) result = "bool";
        else if (l.litKind == Literal::Kind::String) result = "string";
        else {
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
        std::vector<std::string> argTypes;
        for (auto& arg : c.args) argTypes.push_back(typeOf(*arg));
        Symbol* s = table_.lookup(c.name);
        if (!s) { report(e, "call to undeclared function '" + c.name + "'"); break; }
        c.symbol = s;
        if (!s->isFunction()) { report(e, "'" + c.name + "' is not a function"); break; }
        if (c.args.size() != s->paramTypes.size()) {
            report(e, "function '" + c.name + "' expects " + std::to_string(s->paramTypes.size()) +
                      " argument(s), got " + std::to_string(c.args.size()));
        } else {
            for (size_t i = 0; i < c.args.size(); ++i)
                if (argTypes[i] != kError && argTypes[i] != s->paramTypes[i])
                    report(*c.args[i], "argument " + std::to_string(i + 1) + " of call to '" + c.name +
                                       "': cannot pass '" + argTypes[i] + "' as '" + s->paramTypes[i] + "'");
        }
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
Symbol* SemanticAnalyzer::declareSymbol(const Node& at, const std::string& name, const std::string& type,
                                        SymbolKind kind, bool isArray, long long size, bool hasInit) {
    Symbol s;
    s.name = name; s.type = type; s.kind = kind;
    s.line = at.line; s.column = at.column;
    s.isArray = isArray; s.arraySize = size; s.hasInit = hasInit;
    const Symbol* prev = nullptr;
    Symbol* p = table_.declare(s, &prev);
    if (!p)
        report(at, "redefinition of '" + name + "' (previously declared at " +
                   std::to_string(prev->line) + ":" + std::to_string(prev->column) + ")");
    return p;
}
// Value of a constant expression (literals and operators on literals); bool is 1/0.
// Returns nullopt if the expression is not constant, if it divides by zero, or if any
// intermediate result leaves the 32-bit int range. In that case the value is simply not
// computed (the initializer expression stays available in Symbol::initExpr).
// Every operand is already within int range (each step is checked), so the products and
// sums below can never overflow long long.
static bool fitsInt(long long v) { return v >= -2147483648LL && v <= 2147483647LL; }
static std::optional<long long> checkedInt(long long v) {
    if (!fitsInt(v)) return std::nullopt;
    return v;
}
static std::optional<long long> evalConst(const Expr& e) {
    switch (e.kind) {
    case NodeKind::Literal: {
        auto& l = static_cast<const Literal&>(e);
        if (l.litKind == Literal::Kind::Bool) return l.text == "true" ? 1 : 0;
        if (l.litKind == Literal::Kind::Int) {
            try { return checkedInt(std::stoll(l.text)); } catch (const std::exception&) { return std::nullopt; }
        }
        return std::nullopt;
    }
    case NodeKind::UnaryExpr: {
        auto& u = static_cast<const UnaryExpr&>(e);
        auto v = evalConst(*u.operand);
        if (!v) return std::nullopt;
        if (u.op == UnaryOp::Neg) return checkedInt(-*v);
        if (u.op == UnaryOp::Not) return *v ? 0 : 1;
        return std::nullopt;
    }
    case NodeKind::BinaryExpr: {
        auto& b = static_cast<const BinaryExpr&>(e);
        auto l = evalConst(*b.left);
        auto r = evalConst(*b.right);
        if (!l || !r) return std::nullopt;
        const std::string& op = b.op;
        if (op == "+") return checkedInt(*l + *r);
        if (op == "-") return checkedInt(*l - *r);
        if (op == "*") return checkedInt(*l * *r);
        if (op == "/") return *r == 0 ? std::nullopt : checkedInt(*l / *r);
        if (op == "%") return *r == 0 ? std::nullopt : checkedInt(*l % *r);
        if (op == "<")  return *l < *r;
        if (op == "<=") return *l <= *r;
        if (op == ">")  return *l > *r;
        if (op == ">=") return *l >= *r;
        if (op == "==") return *l == *r;
        if (op == "!=") return *l != *r;
        if (op == "and") return (*l && *r) ? 1 : 0;
        if (op == "or")  return (*l || *r) ? 1 : 0;
        return std::nullopt;
    }
    default: return std::nullopt;
    }
}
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
    Symbol* sym = declareSymbol(d, d.name, declType, SymbolKind::Variable, d.isArray, d.arraySize,
                                d.init != nullptr || d.hasInitList);
    if (sym) {                                       
        sym->initExpr = d.init.get();
        for (auto& e : d.initList) sym->initList.push_back(e.get());
        if (d.init && !d.isArray) sym->constValue = evalConst(*d.init);
    }
}
void SemanticAnalyzer::analyzeConstDecl(ConstDecl& d) {
    std::string declType = typeName(d.type);
    if (d.type == TypeKind::Void)
        report(d, "constant '" + d.name + "' cannot have type 'void'");
    if (d.init) {
        checkAssignTypes(declType, typeOf(*d.init), *d.init);
        checkGlobalConst(*d.init, d.name);
    }
    Symbol* sym = declareSymbol(d, d.name, declType, SymbolKind::Constant, false, 0, true);
    if (sym && d.init) {
        sym->initExpr = d.init.get();
        sym->constValue = evalConst(*d.init);
    }
}
void SemanticAnalyzer::analyzeAssign(AssignStmt& s) {
    std::string tt = typeOf(*s.target);
    std::string vt = typeOf(*s.value);
    if (!isLValue(*s.target)) { report(s, "invalid assignment target"); return; }
    if (tt == kError) return;
    if (!checkAssignable(*s.target)) return;
    checkAssignTypes(tt, vt, *s.value);
}
void SemanticAnalyzer::checkCondition(Expr& cond, const char* what) {
    std::string t = typeOf(cond);
    if (t != "bool" && t != kError)
        report(cond, std::string("condition of '") + what + "' must be 'bool', got '" + t + "'");
}
void SemanticAnalyzer::analyzeBody(Stmt& body) {
    if (body.kind == NodeKind::Block) { analyzeNode(body); return; }   
    table_.pushScope();                                               
    analyzeNode(body);
    table_.popScope();
}
void SemanticAnalyzer::analyzeFunction(FunctionDecl& f) {
    Symbol fs;
    fs.name = f.name; fs.type = typeName(f.returnType); fs.kind = SymbolKind::Function;
    fs.line = f.line; fs.column = f.column; fs.hasInit = true;
    for (auto& p : f.params) fs.paramTypes.push_back(typeName(p->type));
    const Symbol* prev = nullptr;
    Symbol* sym = table_.declare(fs, &prev);
    if (!sym)
        report(f, "redefinition of '" + f.name + "' (previously declared at " +
                  std::to_string(prev->line) + ":" + std::to_string(prev->column) + ")");
    table_.pushScope();                       
    for (auto& p : f.params)
        declareSymbol(*p, p->name, typeName(p->type), SymbolKind::Parameter, false, 0, true);
    const Symbol* saved = currentFunction_;
    currentFunction_ = sym ? sym : prev;
    if (f.body) for (auto& st : f.body->stmts) analyzeNode(*st);
    currentFunction_ = saved;
    table_.popScope();
}
void SemanticAnalyzer::analyzeFor(ForStmt& s) {
    table_.pushScope();                               
    if (s.init) analyzeNode(*s.init);
    if (s.cond) checkCondition(*s.cond, "for");      
    if (s.post) analyzeNode(*s.post);
    ++loopDepth_;
    analyzeBody(*s.body);                            
    --loopDepth_;
    table_.popScope();
}
void SemanticAnalyzer::analyzeReturn(ReturnStmt& s) {
    std::string vt = s.value ? typeOf(*s.value) : "void";
    if (!currentFunction_) { report(s, "'return' outside of a function"); return; }
    const std::string& rt = currentFunction_->type;
    const std::string& fn = currentFunction_->name;
    if (rt == "void") {
        if (s.value) report(*s.value, "void function '" + fn + "' should not return a value");
    } else if (!s.value) {
        report(s, "function '" + fn + "' must return a value of type '" + rt + "'");
    } else if (vt != kError && vt != rt) {
        report(*s.value, "cannot return '" + vt + "' from function '" + fn + "' returning '" + rt + "'");
    }
}
void SemanticAnalyzer::analyzePrint(PrintStmt& s) {
    std::string t = typeOf(*s.expr);       
    if (t == "void") report(*s.expr, "cannot print a value of type 'void'");
}
void SemanticAnalyzer::analyzeNode(Node& n) {
    switch (n.kind) {
    case NodeKind::VarDecl:    analyzeVarDecl(static_cast<VarDecl&>(n)); break;
    case NodeKind::ConstDecl:  analyzeConstDecl(static_cast<ConstDecl&>(n)); break;
    case NodeKind::AssignStmt: analyzeAssign(static_cast<AssignStmt&>(n)); break;
    case NodeKind::ExprStmt: {
        auto& s = static_cast<ExprStmt&>(n);
        if (typeOf(*s.expr) == "string")            
            report(*s.expr, "string literal is only allowed directly in 'print'");
        break;
    }
    case NodeKind::PrintStmt:  analyzePrint(static_cast<PrintStmt&>(n)); break;
    case NodeKind::Block: {
        table_.pushScope();
        for (auto& st : static_cast<Block&>(n).stmts) analyzeNode(*st);
        table_.popScope();
        break;
    }
    case NodeKind::IfStmt: {
        auto& s = static_cast<IfStmt&>(n);
        checkCondition(*s.cond, "if");
        analyzeBody(*s.thenBranch);
        if (s.elseBranch) analyzeBody(*s.elseBranch);
        break;
    }
    case NodeKind::WhileStmt: {
        auto& s = static_cast<WhileStmt&>(n);
        checkCondition(*s.cond, "while");
        ++loopDepth_;
        analyzeBody(*s.body);
        --loopDepth_;
        break;
    }
    case NodeKind::ForStmt:      analyzeFor(static_cast<ForStmt&>(n)); break;
    case NodeKind::ReturnStmt:   analyzeReturn(static_cast<ReturnStmt&>(n)); break;
    case NodeKind::BreakStmt:
        if (loopDepth_ == 0) report(n, "'break' outside of a loop");
        break;
    case NodeKind::ContinueStmt:
        if (loopDepth_ == 0) report(n, "'continue' outside of a loop");
        break;
    case NodeKind::FunctionDecl: analyzeFunction(static_cast<FunctionDecl&>(n)); break;
    default: break;
    }
}
bool SemanticAnalyzer::analyze(Program& p) {
    for (auto& d : p.decls) analyzeNode(*d);
    return errors_.empty();
}
} // namespace minic