/*semantic.cpp - implementation of the semantic analyzer (see semantic.hpp)
How to read this file:
1. typeOf(...)            computes the type of any expression
2. helpers                shared checks (assignment, redeclaration, constants)
3. declarations/assign    var, const, assignment
4. conditions/bodies      if / while / for and implicit scopes
5. functions/return       function declarations, return, print
6. analyzeNode / analyze  the entry points that walk the AST*/
#include "minic/semantic.hpp"
#include <optional>
#include <stdexcept>
namespace minic {
// The "type" we use after an error was already reported (see semantic.hpp).
const char* const SemanticAnalyzer::kError = "error";
// Turns an error into the text shown to the user.
std::string SemanticError::format() const {
    return "Semantic error at " + std::to_string(line) + ":" + std::to_string(column) + ": " + message;
}
// Record an error at the position of an AST node.
void SemanticAnalyzer::report(const Node& at, const std::string& msg) {
    errors_.push_back({at.line, at.column, msg});
}
// evalConst is defined further down; typeOf needs it for the constant array-index check.
static std::optional<long long> evalConst(const Expr& e);
//"used before declaration" support (see semantic.hpp):
// The declared name of a declaration node, or nullptr if the node is not a declaration.
static const std::string* declName(const Node& n) {
    switch (n.kind) {
    case NodeKind::VarDecl:      return &static_cast<const VarDecl&>(n).name;
    case NodeKind::ConstDecl:    return &static_cast<const ConstDecl&>(n).name;
    case NodeKind::FunctionDecl: return &static_cast<const FunctionDecl&>(n).name;
    default:                     return nullptr;
    }
}
// Mark a declaration as pending (its name is declared later in the current block).
void SemanticAnalyzer::addPending(const Node& n) {
    if (const std::string* name = declName(n))
        if (pendingNodes_.insert(&n).second) ++pendingNames_[*name];
}

// The declaration has been analyzed, so it is no longer pending.
void SemanticAnalyzer::removePending(const Node& n) {
    if (const std::string* name = declName(n))
        if (pendingNodes_.erase(&n)) --pendingNames_[*name];
}

// True if some declaration of this name is still waiting to be analyzed.
bool SemanticAnalyzer::isPending(const std::string& name) const {
    auto it = pendingNames_.find(name);
    return it != pendingNames_.end() && it->second > 0;
}

// An "lvalue" is something we can assign to: a variable or an array element.
static bool isLValue(const Expr& e) {
    return e.kind == NodeKind::Identifier || e.kind == NodeKind::ArrayAccess;
}

//1. expression types
// Computes the type of an expression and stores it on the node (annotatedType).
std::string SemanticAnalyzer::typeOf(Expr& e) {
    std::string result = kError;   // stays "error" unless a case below finds a valid type
    switch (e.kind) {
    case NodeKind::Literal: {
        auto& l = static_cast<Literal&>(e);
        if (l.litKind == Literal::Kind::Bool) result = "bool";
        else if (l.litKind == Literal::Kind::String) result = "string";
        else {
            // We treat int as a signed 32-bit number (max 2147483647).
            // A negative number is written as the unary minus applied to a literal.
            try {
                long long v = std::stoll(l.text);
                if (v > 2147483647LL) report(e, "integer literal too large");
                else result = "int";
            } catch (const std::exception&) {
                report(e, "integer literal too large");   // the text does not even fit in long long
            }
        }
        break;
    }
    case NodeKind::Identifier: {
        // A plain name: find its declaration and use its type.
        auto& id = static_cast<Identifier&>(e);
        Symbol* s = table_.lookup(id.name);
        if (!s) {
            report(e, isPending(id.name) ? "variable '" + id.name + "' used before declaration"
                                         : "use of undeclared identifier '" + id.name + "'");
            break;
        }
        id.symbol = s;   // remember which declaration this name refers to
        if (s->isFunction()) report(e, "'" + id.name + "' is a function, not a variable");
        else if (s->isArray) report(e, "array '" + id.name + "' used without an index");
        else result = s->type;
        break;
    }
    case NodeKind::ArrayAccess: {
        // a[i]: 'a' must be an array and the index must be an int.
        auto& a = static_cast<ArrayAccess&>(e);
        std::string it = typeOf(*a.index);   // always analyze the index, even if 'a' is wrong
        Symbol* s = table_.lookup(a.name);
        if (!s) {
            report(e, isPending(a.name) ? "variable '" + a.name + "' used before declaration"
                                        : "use of undeclared identifier '" + a.name + "'");
            break;
        }
        a.symbol = s;
        if (!s->isArray) { report(e, "'" + a.name + "' is not an array"); break; }
        if (it != "int" && it != kError)
            report(*a.index, "array index must be 'int', got '" + it + "'");
        // A constant index (like a[3] or a[-1]) can be checked against the array size right now.
        if (it == "int" && s->arraySize > 0) {
            auto v = evalConst(*a.index);
            if (v && (*v < 0 || *v >= s->arraySize))
                report(*a.index, "array index " + std::to_string(*v) + " is out of bounds for array '" +
                                 a.name + "' of size " + std::to_string(s->arraySize));
        }
        result = s->type;   // the type of one element
        break;
    }
    case NodeKind::CallExpr: {
        // f(args): 'f' must be a function, and the arguments must match its parameters.
        auto& c = static_cast<CallExpr&>(e);
        std::vector<std::string> argTypes;
        for (auto& arg : c.args) argTypes.push_back(typeOf(*arg));   // analyze every argument first
        Symbol* s = table_.lookup(c.name);
        if (!s) {
            report(e, isPending(c.name) ? "function '" + c.name + "' used before declaration"
                                        : "call to undeclared function '" + c.name + "'");
            break;
        }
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
        result = s->type;   // the return type is known even if an argument was wrong (no cascading errors)
        break;
    }
    case NodeKind::UnaryExpr:  result = typeOfUnary(static_cast<UnaryExpr&>(e)); break;
    case NodeKind::BinaryExpr: result = typeOfBinary(static_cast<BinaryExpr&>(e)); break;
    default: break;
    }
    e.annotatedType = result;   // write the answer on the node
    return result;
}

// Unary operators: -x, not x, and the increment/decrement family (++x, x++, --x, x--).
std::string SemanticAnalyzer::typeOfUnary(UnaryExpr& e) {
    std::string t = typeOf(*e.operand);
    switch (e.op) {
    case UnaryOp::Neg:   // -x needs an int
        if (t == kError) return kError;
        if (t != "int") { report(e, "operator '-' requires 'int' operand, got '" + t + "'"); return kError; }
        return "int";
    case UnaryOp::Not:   // not x needs a bool
        if (t == kError) return kError;
        if (t != "bool") { report(e, "operator 'not' requires 'bool' operand, got '" + t + "'"); return kError; }
        return "bool";
    default: {           // ++ and -- change their operand, so it must be a non-final int variable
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

// Binary operators. Both sides are always analyzed, so independent errors on the
// left and on the right are both reported.
std::string SemanticAnalyzer::typeOfBinary(BinaryExpr& e) {
    std::string l = typeOf(*e.left);
    std::string r = typeOf(*e.right);
    if (l == kError || r == kError) return kError;   // an error was already reported below this node
    const std::string& op = e.op;
    // Reports "operator X requires ... operands" and returns the error type.
    auto bad = [&](const char* need) {
        report(e, "operator '" + op + "' requires " + need + " operands, got '" + l + "' and '" + r + "'");
        return std::string(kError);
    };
    // Arithmetic: int op int -> int
    if (op == "+" || op == "-" || op == "*" || op == "/" || op == "%")
        return (l == "int" && r == "int") ? "int" : bad("'int'");
    // Ordering comparisons: int op int -> bool
    if (op == "<" || op == "<=" || op == ">" || op == ">=")
        return (l == "int" && r == "int") ? "bool" : bad("'int'");
    // Equality: both sides must have the same type (int or bool) -> bool
    if (op == "==" || op == "!=") {
        if (l == r && (l == "int" || l == "bool")) return "bool";
        report(e, "operator '" + op + "' requires operands of the same type ('int' or 'bool'), got '" + l + "' and '" + r + "'");
        return kError;
    }
    // Logic: bool op bool -> bool
    if (op == "and" || op == "or")
        return (l == "bool" && r == "bool") ? "bool" : bad("'bool'");
    report(e, "unknown operator '" + op + "'");
    return kError;
}

/*2. helpers
The target of an assignment (or of ++/--) must be a variable that is not "final".
Call this AFTER typeOf(target), because typeOf is what fills in target.symbol.*/
bool SemanticAnalyzer::checkAssignable(const Expr& target) {
    if (!isLValue(target)) return false;
    auto* s = static_cast<const Symbol*>(target.symbol);
    if (!s) return false;   // the name was undeclared; that error was already reported
    if (s->isFinal()) {
        report(target, "cannot assign to constant '" + s->name + "'");
        return false;
    }
    return true;
}

// Both sides of an assignment (or initialization) must have the same type.
void SemanticAnalyzer::checkAssignTypes(const std::string& to, const std::string& from, const Node& at) {
    if (to == kError || from == kError || to == from) return;
    report(at, "cannot assign '" + from + "' to '" + to + "'");
}

/*Add a symbol to the current scope. If the name is already declared in this scope,
report a redefinition error and return nullptr.*/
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

/*Value of a constant expression (literals and operators on literals); bool is 1/0.
Returns nullopt if the expression is not constant, if it divides by zero, or if any
intermediate result leaves the 32-bit int range. In that case the value is simply not
computed (the initializer expression stays available in Symbol::initExpr).
Every operand is already within int range (each step is checked), so the products and
sums below can never overflow long long.*/
static bool fitsInt(long long v) { return v >= -2147483648LL && v <= 2147483647LL; }

// Returns v if it fits in a 32-bit int, otherwise "no value".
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
        return std::nullopt;   // string literals have no numeric value
    }
    case NodeKind::UnaryExpr: {
        auto& u = static_cast<const UnaryExpr&>(e);
        auto v = evalConst(*u.operand);
        if (!v) return std::nullopt;
        if (u.op == UnaryOp::Neg) return checkedInt(-*v);
        if (u.op == UnaryOp::Not) return *v ? 0 : 1;
        return std::nullopt;   // ++ and -- are not constant
    }
    case NodeKind::BinaryExpr: {
        auto& b = static_cast<const BinaryExpr&>(e);
        auto l = evalConst(*b.left);
        auto r = evalConst(*b.right);
        if (!l || !r) return std::nullopt;   // one side is not constant
        const std::string& op = b.op;
        if (op == "+") return checkedInt(*l + *r);
        if (op == "-") return checkedInt(*l - *r);
        if (op == "*") return checkedInt(*l * *r);
        if (op == "/") return *r == 0 ? std::nullopt : checkedInt(*l / *r);   // no division by zero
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
    default: return std::nullopt;   // names, calls, array accesses: not constant
    }
}

/*A global initializer must be a constant expression: literals, and operators applied
only to literals (for example 2 + 3 * 4, but not another variable).*/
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

// Applies the rule above, but only at global level (scope depth 0).
void SemanticAnalyzer::checkGlobalConst(const Expr& e, const std::string& name) {
    if (table_.depth() == 0 && !isConstExpr(e))
        report(e, "initializer of global '" + name + "' must be a constant expression");
}

//3. declarations and assignment
// int x = e;   bool b;   int a[3] = {1, 2};
void SemanticAnalyzer::analyzeVarDecl(VarDecl& d) {
    std::string declType = typeName(d.type);
    if (d.type == TypeKind::Void)
        report(d, "variable '" + d.name + "' cannot have type 'void'");
    if (d.isArray && d.arraySize <= 0)
        report(d, "size of array '" + d.name + "' must be greater than zero");

    if (d.hasInitList) {
        // "= { ... }" is only valid for arrays and may not be longer than the array.
        if (!d.isArray)
            report(d, "initializer list for non-array variable '" + d.name + "'");
        else if (static_cast<long long>(d.initList.size()) > d.arraySize)
            report(d, "too many initializers for array '" + d.name + "' (size " +
                      std::to_string(d.arraySize) + ", got " + std::to_string(d.initList.size()) + ")");
        // Every element must have the array's element type.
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
    // The initial value was analyzed BEFORE the name is registered, so "int x = x;"
    // reports x as undeclared (as in C, the new x is not visible in its own initializer).
    Symbol* sym = declareSymbol(d, d.name, declType, SymbolKind::Variable, d.isArray, d.arraySize,
                                d.init != nullptr || d.hasInitList);
    if (sym) {   // keep the initial value reachable from the symbol table
        sym->initExpr = d.init.get();
        for (auto& e : d.initList) sym->initList.push_back(e.get());
        if (d.init && !d.isArray) sym->constValue = evalConst(*d.init);
    }
    removePending(d);   // the declaration is done, so the name is no longer "pending"
}

// final int x = e;   (a constant: it always has an initial value and can never be assigned)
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
    removePending(d);
}

// target = value;   The target must be a non-final variable and both sides need the same type.
void SemanticAnalyzer::analyzeAssign(AssignStmt& s) {
    std::string tt = typeOf(*s.target);
    std::string vt = typeOf(*s.value);   // analyze both sides so every error inside them is reported
    if (!isLValue(*s.target)) { report(s, "invalid assignment target"); return; }
    if (tt == kError) return;
    if (!checkAssignable(*s.target)) return;
    checkAssignTypes(tt, vt, *s.value);
}

//4. conditions and bodies
// The condition of if / while / for must be a bool. `what` is the keyword used in the message.
void SemanticAnalyzer::checkCondition(Expr& cond, const char* what) {
    std::string t = typeOf(cond);
    if (t != "bool" && t != kError)
        report(cond, std::string("condition of '") + what + "' must be 'bool', got '" + t + "'");
}

/*Analyze the body of an if / else / while / for.
A body written with braces is a Block and makes its own scope. A single statement
without braces gets an "implicit" scope, so "if (c) int y = 1;" does not leak y.*/
void SemanticAnalyzer::analyzeBody(Stmt& body) {
    if (body.kind == NodeKind::Block) { analyzeNode(body); return; }   // a Block creates its own scope
    table_.pushScope();                                               // implicit scope
    analyzeNode(body);
    table_.popScope();
}

//5. functions, return, print
void SemanticAnalyzer::analyzeFunction(FunctionDecl& f) {
    // Build the symbol that describes the function: its name, return type and parameter types.
    Symbol fs;
    fs.name = f.name; fs.type = typeName(f.returnType); fs.kind = SymbolKind::Function;
    fs.line = f.line; fs.column = f.column; fs.hasInit = true;
    for (auto& p : f.params) fs.paramTypes.push_back(typeName(p->type));
    // The function is registered BEFORE its body is analyzed, so it can call itself (recursion).
    const Symbol* prev = nullptr;
    Symbol* sym = table_.declare(fs, &prev);
    if (!sym)
        report(f, "redefinition of '" + f.name + "' (previously declared at " +
                  std::to_string(prev->line) + ":" + std::to_string(prev->column) + ")");
    removePending(f);   // the function name is declared now

    // The parameters and the body share ONE scope, so declaring a local variable with
    // the same name as a parameter is a redefinition error.
    table_.pushScope();
    for (auto& p : f.params)
        declareSymbol(*p, p->name, typeName(p->type), SymbolKind::Parameter, false, 0, true);
    const Symbol* saved = currentFunction_;   // remember it so return statements know their function
    // If this is a redefinition, `sym` is null. We still check the body's return statements
    // against THIS declaration (fs), so they do not produce a wrong "return outside of a function".
    currentFunction_ = sym ? sym : &fs;
    if (f.body) for (auto& st : f.body->stmts) addPending(*st);   // names declared in the body are pending
    if (f.body) for (auto& st : f.body->stmts) analyzeNode(*st);
    currentFunction_ = saved;
    table_.popScope();
}

// for (init; cond; post) body
void SemanticAnalyzer::analyzeFor(ForStmt& s) {
    table_.pushScope();                               // header scope: a variable declared in init lives only inside this for
    if (s.init) analyzeNode(*s.init);
    if (s.cond) checkCondition(*s.cond, "for");       // an empty condition means "always true"
    if (s.post) analyzeNode(*s.post);
    ++loopDepth_;                                     // break / continue are allowed inside the body
    analyzeBody(*s.body);                             // the body scope is nested inside the header scope
    --loopDepth_;
    table_.popScope();
}

// return;   return e;   The result must fit the return type of the current function.
void SemanticAnalyzer::analyzeReturn(ReturnStmt& s) {
    std::string vt = s.value ? typeOf(*s.value) : "void";   // "return;" counts as returning void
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

// print e;   A string literal is allowed here, but a void value cannot be printed.
void SemanticAnalyzer::analyzePrint(PrintStmt& s) {
    std::string t = typeOf(*s.expr);       // a string literal is only allowed directly inside print
    if (t == "void") report(*s.expr, "cannot print a value of type 'void'");
}

// 6. entry points
// Analyze one declaration or statement. This is a big switch on the kind of the node.
void SemanticAnalyzer::analyzeNode(Node& n) {
    switch (n.kind) {
    case NodeKind::VarDecl:    analyzeVarDecl(static_cast<VarDecl&>(n)); break;
    case NodeKind::ConstDecl:  analyzeConstDecl(static_cast<ConstDecl&>(n)); break;
    case NodeKind::AssignStmt: analyzeAssign(static_cast<AssignStmt&>(n)); break;
    case NodeKind::ExprStmt: {
        // An expression used as a statement, such as a call "f();" or "i++;".
        auto& s = static_cast<ExprStmt&>(n);
        if (typeOf(*s.expr) == "string")             // a string literal is only allowed directly inside print
            report(*s.expr, "string literal is only allowed directly in 'print'");
        break;
    }
    case NodeKind::PrintStmt:  analyzePrint(static_cast<PrintStmt&>(n)); break;
    case NodeKind::Block: {
        // { ... } opens a new scope, analyzes every statement, then closes the scope.
        table_.pushScope();
        for (auto& st : static_cast<Block&>(n).stmts) addPending(*st);   // names declared in this block are pending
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
        ++loopDepth_;   // break / continue are allowed inside the body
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
    default: break;   // other nodes (such as Program or Param) are handled by their parents
    }
}

// Analyze the whole program: every top-level declaration, in file order.
// Returns true if no semantic error was found.
bool SemanticAnalyzer::analyze(Program& p) {
    for (auto& d : p.decls) addPending(*d);   // every global name is pending until its declaration is analyzed
    for (auto& d : p.decls) analyzeNode(*d);
    return errors_.empty();
}

} // namespace minic