# Semantic analysis end-to-end results

Build and run from the repository root:

    g++ -std=c++17 -Iinclude src/scanner.cpp src/parser.cpp src/ast_dump.cpp src/symbol.cpp src/semantic.cpp examples/semantic_demo.cpp -o semantic_demo.exe
    semantic_demo.exe tests/semantic/valid_all.mc

| Input file | Observed result |
|---|---|
| `tests/integration/demo_valid.mc` | `Semantic analysis OK` |
| `tests/integration/demo_type_error.mc` | `Semantic error at 2:16: cannot assign 'int' to 'bool'` |
| `tests/semantic/valid_all.mc` | `Semantic analysis OK` |
| `tests/semantic/err_types.mc` | 4:15 operator '+' requires 'int' operands; 5:14 cannot assign 'int' to 'bool'; 6:9 condition of 'if' must be 'bool' |
| `tests/semantic/err_final_array.mc` | 3:5 cannot assign to constant 'MAX'; 5:7 array index must be 'int'; 6:5 array 'a' used without an index |
| `tests/semantic/err_call_return.mc` | 5:12 void function should not return a value; 8:5 function must return a value; 11:16 cannot pass 'bool' as 'int'; 12:13 expects 1 argument(s), got 2; 13:13 cannot assign 'void' to 'int'; 14:13 call to undeclared function |
| `tests/semantic/err_scope_loop.mc` | 4:5 redefinition of 'x'; 5:13 undeclared identifier 'z'; 6:5 'break' outside of a loop; 9:11 undeclared identifier 'i' |