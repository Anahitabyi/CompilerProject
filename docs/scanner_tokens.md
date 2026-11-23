# MiniC scanner contract (days 1-2)

Include minic/scanner.hpp and link src/scanner.cpp. Call minic::scan(source). Each token has category, lexeme, line and column. Locations start at 1. EOF has empty lexeme. Identifiers use ASCII letters and underscore, followed by letters, underscores or digits. Keywords are case sensitive. Integers are digit sequences. Tabs count as one column. Comments and string literal support are outside this milestone.

| Lexeme / pattern | Syntactic category (token type) |
|---|---|
| `int` | `KW_INT` |
| `bool` | `KW_BOOL` |
| `void` | `KW_VOID` |
| `final` | `KW_FINAL` |
| `if` | `KW_IF` |
| `else` | `KW_ELSE` |
| `while` | `KW_WHILE` |
| `for` | `KW_FOR` |
| `return` | `KW_RETURN` |
| `print` | `KW_PRINT` |
| `true` | `KW_TRUE` |
| `false` | `KW_FALSE` |
| `and` | `KW_AND` |
| `or` | `KW_OR` |
| `not` | `KW_NOT` |
| `break` | `KW_BREAK` |
| `continue` | `KW_CONTINUE` |
| `=` | `ASSIGN` |
| `==` | `EQ` |
| `!=` | `NE` |
| `<` | `LT` |
| `<=` | `LE` |
| `>` | `GT` |
| `>=` | `GE` |
| `+` | `PLUS` |
| `-` | `MINUS` |
| `*` | `STAR` |
| `/` | `SLASH` |
| `%` | `PERCENT` |
| `++` | `INC` |
| `--` | `DEC` |
| `(` | `LPAREN` |
| `)` | `RPAREN` |
| `[` | `LBRACK` |
| `]` | `RBRACK` |
| `{` | `LBRACE` |
| `}` | `RBRACE` |
| `;` | `SEMICOLON` |
| `,` | `COMMA` |
| identifier | IDENT |
| integer | INT_LITERAL |
| end of input | EOF |

Scanner output is a stream of tokens. Each token pairs a syntactic category (part of speech) with its lexeme and records its starting position. Category labels such as IDENT are MiniC team conventions.

Build from the repository root (PowerShell, C++17):

```powershell
g++ -std=c++17 -Iinclude src/scanner.cpp examples/scanner_demo.cpp -o scanner_demo.exe
.\scanner_demo.exe "if ifx"
g++ -std=c++17 -Iinclude src/scanner.cpp tests/scanner_tests.cpp -o scanner_tests.exe
.\scanner_tests.exe
```
