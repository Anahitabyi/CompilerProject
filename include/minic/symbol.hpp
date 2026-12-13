//symbol.hpp - Symbol and SymbolTable (Person 3)
#pragma once
/*The symbol table remembers every name declared in the program (variables, constants, parameters and functions) together with its type and where it was
declared. It is a STACK of scopes:
- entering a block pushes a new scope,
- leaving the block pops it (its names are no longer visible).
This file does not depend on ast.hpp. It only forward-declares Expr.*/
#include <cstddef>
#include <deque>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>
namespace minic {
struct Expr;   // defined in ast.hpp
//What kind of thing a symbol is.
enum class SymbolKind { Variable, Constant, Function, Parameter };
//Everything we know about one declared name.
struct Symbol {
    std::string name;
    std::string type;                      //"int" | "bool" | "void" (for a function: the return type)
    SymbolKind kind = SymbolKind::Variable;
    int line = 0;                          //where it was declared (used in error messages)
    int column = 0;
    int scopeLevel = 0;                    //0 = global, 1 = first nested scope, ...
    bool isArray = false;
    long long arraySize = 0;               //only meaningful if isArray is true
    bool hasInit = false;                  //true if it was declared with an initial value
    std::vector<std::string> paramTypes;   //only for functions, e.g. {"int", "bool"}
    // Initial value (section 11 of the project spec). The pointers refer to AST nodes and
    // stay valid as long as the Program is alive. Empty/null when there is no initial value.
    const Expr* initExpr = nullptr;               //scalar initializer, e.g. the "2 + 3" in "int x = 2 + 3;"
    std::vector<const Expr*> initList;            //elements of an array initializer list "{1, 2, 3}"
    std::optional<long long> constValue;          //computed value if the initializer is a constant
    // expression within int range (bool: 1 or 0)
    bool isFinal() const { return kind == SymbolKind::Constant; }      //declared with "final"
    bool isFunction() const { return kind == SymbolKind::Function; }
};
class SymbolTable {
public:
    SymbolTable() { pushScope(); }         // the global scope always exists
    void pushScope();                      // enter a new (inner) scope
    void popScope();                       // leave the current scope; the global scope is never popped
    int depth() const { return static_cast<int>(scopes_.size()) - 1; }   // 0 = global
    // Registers a symbol in the CURRENT scope.
    // If the name already exists in this scope, nothing is added: it returns nullptr and
    // puts the earlier symbol in `existing`, so the caller can say where it was declared.
    Symbol* declare(Symbol sym, const Symbol** existing = nullptr);
    // Finds a name, starting from the innermost scope and moving outwards.
    // An inner name hides (shadows) an outer name. Returns nullptr if not found.
    Symbol* lookup(const std::string& name) const;
    // Same, but looks only in the current scope.
    Symbol* lookupCurrentScope(const std::string& name) const;
    // All registered symbols in declaration order (including closed scopes); used to print the table.
    const std::deque<Symbol>& all() const { return arena_; }
private:
    // Symbols are stored here and are NOT destroyed by popScope, because the annotated AST
    // points to them (phase 2 reads them later). A deque never moves existing elements when
    // new ones are added, so those pointers stay valid.
    std::deque<Symbol> arena_;
    // One map per open scope: name -> symbol. The last map is the current (innermost) scope.
    std::vector<std::unordered_map<std::string, Symbol*>> scopes_;
};
} // namespace minic