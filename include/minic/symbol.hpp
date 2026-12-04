#pragma once
#include <cstddef>
#include <deque>
#include <string>
#include <unordered_map>
#include <vector>

namespace minic {

enum class SymbolKind { Variable, Constant, Function, Parameter };

struct Symbol {
    std::string name;
    std::string type;                      
    SymbolKind kind = SymbolKind::Variable;
    int line = 0;
    int column = 0;
    int scopeLevel = 0;                   
    bool isArray = false;
    long long arraySize = 0;               
    bool hasInit = false;
    std::vector<std::string> paramTypes;   

    bool isFinal() const { return kind == SymbolKind::Constant; }
    bool isFunction() const { return kind == SymbolKind::Function; }
};

class SymbolTable {
public:
    SymbolTable() { pushScope(); }         

    void pushScope();
    void popScope();                       
    int depth() const { return static_cast<int>(scopes_.size()) - 1; }
    Symbol* declare(Symbol sym, const Symbol** existing = nullptr);
    Symbol* lookup(const std::string& name) const;
    Symbol* lookupCurrentScope(const std::string& name) const;

private:
    std::deque<Symbol> arena_;
    std::vector<std::unordered_map<std::string, Symbol*>> scopes_;
};

} // namespace minic
