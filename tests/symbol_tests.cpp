#include "minic/symbol.hpp"
#include <cstdio>
using namespace minic;

static int failed = 0;
#define CHECK(c) do { if (!(c)) { std::printf("FAIL line %d: %s\n", __LINE__, #c); ++failed; } } while (0)

static Symbol mk(const char* n, const char* t, SymbolKind k = SymbolKind::Variable) {
    Symbol s; s.name = n; s.type = t; s.kind = k; s.line = 1; s.column = 5; return s;
}

int main() {
    // روز ۱: ثبت و جستجوی x
    { SymbolTable t;
      Symbol* p = t.declare(mk("x", "int"));
      CHECK(p != nullptr);
      CHECK(t.lookup("x") == p);
      CHECK(t.lookup("x")->type == "int");
      CHECK(t.lookup("y") == nullptr); }

    // روز ۲: تعریف دوباره در یک حوزه
    { SymbolTable t;
      t.declare(mk("x", "int"));
      const Symbol* prev = nullptr;
      CHECK(t.declare(mk("x", "bool"), &prev) == nullptr);
      CHECK(prev && prev->type == "int");
      CHECK(t.lookup("x")->type == "int"); }

    // روز ۲: shadowing و بازگشت x بیرونی
    { SymbolTable t;
      Symbol* outer = t.declare(mk("x", "int"));
      t.pushScope();
      CHECK(t.lookup("x") == outer);                 // از بیرون پیدا می‌شود
      CHECK(t.lookupCurrentScope("x") == nullptr);
      Symbol* inner = t.declare(mk("x", "bool"));    // سایه‌اندازی مجاز
      CHECK(inner && inner != outer);
      CHECK(t.lookup("x") == inner);
      CHECK(inner->scopeLevel == 1);
      t.popScope();
      CHECK(t.lookup("x") == outer);                 // دوباره بیرونی
      CHECK(inner->type == "bool"); }                // Symbol بعد از pop زنده است

    // خروج از حوزه، نمادهای آن را نامرئی می‌کند
    { SymbolTable t;
      t.pushScope(); t.declare(mk("tmp", "int")); t.popScope();
      CHECK(t.lookup("tmp") == nullptr);
      t.popScope(); t.popScope();                    // pop اضافه سراسری را خراب نکند
      CHECK(t.depth() == 0);
      CHECK(t.declare(mk("g", "int")) != nullptr); }

    // تابع و آرایه
    { SymbolTable t;
      Symbol f = mk("f", "int", SymbolKind::Function); f.paramTypes = {"int", "bool"};
      t.declare(f);
      CHECK(t.lookup("f")->isFunction() && t.lookup("f")->paramTypes.size() == 2);
      Symbol a = mk("a", "int"); a.isArray = true; a.arraySize = 10;
      t.declare(a);
      CHECK(t.lookup("a")->arraySize == 10);
      t.declare(mk("c", "int", SymbolKind::Constant));
      CHECK(t.lookup("c")->isFinal()); }

    std::printf(failed ? "%d FAILED\n" : "all symbol tests passed\n", failed);
    return failed != 0;
}
