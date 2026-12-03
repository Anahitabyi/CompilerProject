#include "minic/symbol.hpp"

namespace minic {

void SymbolTable::pushScope() { scopes_.emplace_back(); }

void SymbolTable::popScope() {
    if (scopes_.size() > 1) scopes_.pop_back();
}

Symbol* SymbolTable::declare(Symbol sym, const Symbol** existing) {
    auto& cur = scopes_.back();
    auto it = cur.find(sym.name);
    if (it != cur.end()) {
        if (existing) *existing = it->second;
        return nullptr;
    }
    sym.scopeLevel = depth();
    arena_.push_back(std::move(sym));
    Symbol* p = &arena_.back();            // deque: اشاره‌گر پایدار می‌ماند
    cur.emplace(p->name, p);
    return p;
}

Symbol* SymbolTable::lookupCurrentScope(const std::string& name) const {
    auto it = scopes_.back().find(name);
    return it == scopes_.back().end() ? nullptr : it->second;
}

Symbol* SymbolTable::lookup(const std::string& name) const {
    for (auto s = scopes_.rbegin(); s != scopes_.rend(); ++s) {
        auto it = s->find(name);
        if (it != s->end()) return it->second;
    }
    return nullptr;
}

} // namespace minic
