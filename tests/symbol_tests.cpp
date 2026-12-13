#include "minic/symbol.hpp"
#include <cstdio>
using namespace minic;
/*Unit tests for SymbolTable (days 1 and 2). Build and run:
g++ -std=c++17 -Iinclude src/symbol.cpp tests/symbol_tests.cpp -o symbol_tests.exe
symbol_tests.exe*/

// Tiny test helper: CHECK prints the failing line and counts failures.
static int failed = 0;
#define CHECK(c) do { if (!(c)) { std::printf("FAIL line %d: %s\n", __LINE__, #c); ++failed; } } while (0)
// Builds a Symbol quickly for the tests.
static Symbol mk(const char* n, const char* t, SymbolKind k = SymbolKind::Variable) {
    Symbol s; s.name = n; s.type = t; s.kind = k; s.line = 1; s.column = 5; return s;
}
int main() {
    // Day 1: register x and look it up
    { SymbolTable t;
      Symbol* p = t.declare(mk("x", "int"));
      CHECK(p != nullptr);
      CHECK(t.lookup("x") == p);
      CHECK(t.lookup("x")->type == "int");
      CHECK(t.lookup("y") == nullptr); }
    // Day 2: declaring the same name twice in one scope is an error
    { SymbolTable t;
      t.declare(mk("x", "int"));
      const Symbol* prev = nullptr;
      CHECK(t.declare(mk("x", "bool"), &prev) == nullptr);
      CHECK(prev && prev->type == "int");
      CHECK(t.lookup("x")->type == "int"); }
    // Day 2: shadowing, and the outer x comes back after the inner scope closes
    { SymbolTable t;
      Symbol* outer = t.declare(mk("x", "int"));
      t.pushScope();
      CHECK(t.lookup("x") == outer);                 // visible from the inner scope
      CHECK(t.lookupCurrentScope("x") == nullptr);
      Symbol* inner = t.declare(mk("x", "bool"));    // shadowing is allowed
      CHECK(inner && inner != outer);
      CHECK(t.lookup("x") == inner);
      CHECK(inner->scopeLevel == 1);
      t.popScope();
      CHECK(t.lookup("x") == outer);                 // the outer x is visible again
      CHECK(inner->type == "bool"); }                // the Symbol is still alive after popScope
    // leaving a scope hides its names
    { SymbolTable t;
      t.pushScope(); t.declare(mk("tmp", "int")); t.popScope();
      CHECK(t.lookup("tmp") == nullptr);
      t.popScope(); t.popScope();                    // extra pops must not break the global scope
      CHECK(t.depth() == 0);
      CHECK(t.declare(mk("g", "int")) != nullptr); }
    // functions and arrays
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