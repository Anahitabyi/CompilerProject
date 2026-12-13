# MiniC Compiler: Front End (Phase 1)

A compiler for the MiniC language, built for the Compiler Design course. This repository implements the front end: lexical analysis, parsing, the AST, the symbol table, and semantic analysis.

This README covers the **semantic analysis and symbol table component (Person 3)** and explains how it connects to the Lexer and Parser.

## Project structure

```
include/minic/
    scanner.hpp      Lexer (Person 1)
    ast.hpp          AST nodes (Person 2)
    parser.hpp       Parser (Person 2)
    symbol.hpp       Symbol and SymbolTable (Person 3)
    semantic.hpp     SemanticAnalyzer (Person 3)
src/
    scanner.cpp, parser.cpp, ast_dump.cpp, symbol.cpp, semantic.cpp
examples/
    semantic_demo.cpp    End-to-end driver: .mc file -> Lexer -> Parser -> semantic analysis
tests/
    symbol_tests.cpp, semantic_tests.cpp    Unit tests on hand-built trees
    integration/                            End-to-end inputs (Person 1)
    semantic/                               Semantic sample programs (.mc)
docs/
    semantic_analysis.md    Symbol table and semantic rules documentation
    semantic_results.md     Results of running the samples end to end
```

## Requirements

`g++` with C++17 support (for example MinGW on Windows). All commands below are run from the repository root.

## Unit tests

```
g++ -std=c++17 -Iinclude src/symbol.cpp tests/symbol_tests.cpp -o symbol_tests.exe
symbol_tests.exe

g++ -std=c++17 -Iinclude src/symbol.cpp src/semantic.cpp tests/semantic_tests.cpp -o semantic_tests.exe
semantic_tests.exe
```

Expected output: `all symbol tests passed` and `all semantic tests passed`.

## Running on a MiniC file

```
g++ -std=c++17 -Iinclude src/scanner.cpp src/parser.cpp src/ast_dump.cpp src/symbol.cpp src/semantic.cpp examples/semantic_demo.cpp -o semantic_demo.exe
semantic_demo.exe tests/semantic/valid_all.mc
semantic_demo.exe tests/semantic/err_types.mc
```

Optional flags (printed only after a successful analysis):

```
semantic_demo.exe tests/semantic/valid_all.mc --ast        # syntax tree
semantic_demo.exe tests/semantic/valid_all.mc --symbols    # symbol table
```

In the Windows cmd shell, write paths with backslashes, for example `tests\semantic\valid_all.mc`.

Output:

| Situation | Output |
|---|---|
| Lexical error | `Lexical error: ...` |
| Syntax error | `Syntax error at <line>:<column>: ...` (semantic analysis is skipped) |
| Semantic error | `Semantic error at <line>:<column>: ...` |
| No errors | `Semantic analysis OK` |

## Sample programs

| File | Content | Expected result |
|---|---|---|
| `tests/semantic/valid_all.mc` | Globals, `final`, recursion, arrays, `for`, `while`, `break`, boolean logic | `Semantic analysis OK` |
| `tests/semantic/err_types.mc` | Type errors in an expression, an assignment, and an `if` condition | 3 errors (lines 4, 5, 6) |
| `tests/semantic/err_final_array.mc` | Assignment to `final`, `bool` array index, array used without an index | 3 errors (lines 3, 5, 6) |
| `tests/semantic/err_call_return.mc` | Invalid `return` statements and calls | 6 errors (lines 5, 8, 11 to 14) |
| `tests/semantic/err_scope_loop.mc` | Redefinition, undeclared names, `break` outside a loop | 4 errors (lines 4, 5, 6, 9) |
| `tests/semantic/err_before_decl_bounds.mc` | Use before declaration (variable and function), constant array index out of bounds | 4 errors (lines 4, 9, 10, 11) |

## Using the analyzer in code

```cpp
#include "minic/parser.hpp"
#include "minic/scanner.hpp"
#include "minic/semantic.hpp"

auto tokens = minic::scan(source);
minic::ParseResult r = minic::parse(tokens);
if (r.errors.empty()) {
    minic::SemanticAnalyzer analyzer;
    if (!analyzer.analyze(*r.ast)) {
        for (auto& e : analyzer.errors()) std::cout << e.format() << "\n";
    }
}
```

After a successful analysis, every expression node carries two fields: `annotatedType` (`"int"`, `"bool"`, or `"void"`) and `symbol` (a pointer to the definition, read with `static_cast<const minic::Symbol*>`).

## Further documentation

The symbol table, scoping rules, type rules, error format and positions, and design decisions are described in [`docs/semantic_analysis.md`](docs/semantic_analysis.md).