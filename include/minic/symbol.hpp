#pragma once
// Symbol and SymbolTable (Person 3)
// Independent of ast.hpp: only forward-declares Expr.
#include <cstddef>
#include <deque>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>
namespace minic {
struct Expr;   // defined in ast.hpp
enum class SymbolKind { Variable, Constant, Function, Parameter };
struct Symbol {
    std::string name;
    std::string type;                      // "int" | "bool" | "void" (for a function: the return type)
    SymbolKind kind = SymbolKind::Variable;
    int line = 0;
    int column = 0;
    int scopeLevel = 0;                    // 0 = global
    bool isArray = false;
    long long arraySize = 0;               // only if isArray
    bool hasInit = false;
    std::vector<std::string> paramTypes;   // only for functions
    // Initial value (section 11 of the project spec). The pointers refer to AST nodes and
    // stay valid as long as the Program is alive. Empty/null when there is no initial value.
    const Expr* initExpr = nullptr;               // scalar initializer
    std::vector<const Expr*> initList;            // elements of an array initializer list
    std::optional<long long> constValue;          // computed value if the initializer is a constant
                                                  // expression within int range (bool: 1 or 0)
    bool isFinal() const { return kind == SymbolKind::Constant; }
    bool isFunction() const { return kind == SymbolKind::Function; }
};
class SymbolTable {
public:
    SymbolTable() { pushScope(); }         // global scope
    void pushScope();
    void popScope();                       // the global scope is never popped
    int depth() const { return static_cast<int>(scopes_.size()) - 1; }
    // Registers in the current scope. If the name already exists in this scope, returns nullptr
    // and puts the earlier symbol in `existing` (so the error can name its location).
    Symbol* declare(Symbol sym, const Symbol** existing = nullptr);
    // Lookup from the innermost scope outwards; nullptr if not found.
    Symbol* lookup(const std::string& name) const;
    Symbol* lookupCurrentScope(const std::string& name) const;
    // All registered symbols in declaration order (including closed scopes); used to print the table.
    const std::deque<Symbol>& all() const { return arena_; }
private:
    // Symbols live in an arena and are NOT destroyed by popScope, because the annotated AST
    // points to them (phase 2).
    std::deque<Symbol> arena_;
    std::vector<std::unordered_map<std::string, Symbol*>> scopes_;
};
} // namespace minic