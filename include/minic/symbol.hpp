#pragma once
// Symbol و جدول نمادها (نفر ۳) - روز ۱ و ۲
// به ast.hpp وابسته نیست؛ ast.hpp می‌تواند فقط `struct Symbol;` را forward-declare کند
// یا این فایل را include کند.
#include <cstddef>
#include <deque>
#include <string>
#include <unordered_map>
#include <vector>

namespace minic {

enum class SymbolKind { Variable, Constant, Function, Parameter };

struct Symbol {
    std::string name;
    std::string type;                      // "int" | "bool" | "void" (برای تابع: نوع بازگشتی)
    SymbolKind kind = SymbolKind::Variable;
    int line = 0;
    int column = 0;
    int scopeLevel = 0;                    // 0 = سراسری
    bool isArray = false;
    long long arraySize = 0;               // فقط اگر isArray
    bool hasInit = false;
    std::vector<std::string> paramTypes;   // فقط برای تابع

    bool isFinal() const { return kind == SymbolKind::Constant; }
    bool isFunction() const { return kind == SymbolKind::Function; }
};

class SymbolTable {
public:
    SymbolTable() { pushScope(); }         // حوزهٔ سراسری

    void pushScope();
    void popScope();                       // حوزهٔ سراسری را نمی‌توان pop کرد
    int depth() const { return static_cast<int>(scopes_.size()) - 1; }

    // ثبت در حوزهٔ جاری. اگر نام در همین حوزه وجود داشته باشد nullptr برمی‌گرداند
    // (و قبلی در `existing` قرار می‌گیرد تا پیام خطا بتواند محل تعریف قبلی را بگوید).
    Symbol* declare(Symbol sym, const Symbol** existing = nullptr);

    // جستجو از داخلی‌ترین حوزه به بیرون؛ nullptr اگر پیدا نشد
    Symbol* lookup(const std::string& name) const;
    Symbol* lookupCurrentScope(const std::string& name) const;

private:
    // Symbolها در arena نگهداری می‌شوند و با popScope از بین نمی‌روند،
    // چون AST حاشیه‌نویسی‌شده به آن‌ها اشاره می‌کند (فاز دوم).
    std::deque<Symbol> arena_;
    std::vector<std::unordered_map<std::string, Symbol*>> scopes_;
};

} // namespace minic
