// symbol.cpp - implementation of SymbolTable (see symbol.hpp for the big picture)
#include "minic/symbol.hpp"
namespace minic {
// Open a new, empty scope on top of the stack.
void SymbolTable::pushScope() { scopes_.emplace_back(); }
/*Close the innermost scope. Its names disappear from lookups, but the Symbol objects
themselves stay alive in arena_. The global scope (the first one) is never removed.*/
void SymbolTable::popScope() {
    if (scopes_.size() > 1) scopes_.pop_back();
}
// Add a symbol to the current scope.
Symbol* SymbolTable::declare(Symbol sym, const Symbol** existing) {
    auto& cur = scopes_.back();
    auto it = cur.find(sym.name);
    if (it != cur.end()) {
        // Redefinition in the same scope is not allowed. Report the earlier symbol back.
        if (existing) *existing = it->second;
        return nullptr;
    }
    sym.scopeLevel = depth();
    arena_.push_back(std::move(sym));
    Symbol* p = &arena_.back(); // deque: this pointer stays valid
    cur.emplace(p->name, p);
    return p;
}
// Look only at the innermost scope.
Symbol* SymbolTable::lookupCurrentScope(const std::string& name) const {
    auto it = scopes_.back().find(name);
    return it == scopes_.back().end() ? nullptr : it->second;
}
/*Look from the innermost scope outwards and return the first match (this is what makes
an inner variable shadow an outer one with the same name).*/
Symbol* SymbolTable::lookup(const std::string& name) const {
    for (auto s = scopes_.rbegin(); s != scopes_.rend(); ++s) {
        auto it = s->find(name);
        if (it != s->end()) return it->second;
    }
    return nullptr;
}
} // namespace minic