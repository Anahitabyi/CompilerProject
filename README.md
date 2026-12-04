# MiniC Compiler: Front End (فاز اول)

کامپایلر زبان MiniC برای درس اصول طراحی کامپایلر. این مخزن Front End را پیاده می‌کند: تحلیل واژگانی، تحلیل نحوی، AST، جدول نمادها و تحلیل معنایی.

این README مربوط به **بخش تحلیل معنایی و جدول نمادها (نفر ۳)** است و نحوهٔ اتصال آن به Lexer و Parser را توضیح می‌دهد.

## ساختار پروژه

```
include/minic/
    scanner.hpp      Lexer (نفر ۱)
    ast.hpp          گره‌های AST (نفر ۲)
    parser.hpp       Parser (نفر ۲)
    symbol.hpp       Symbol و SymbolTable (نفر ۳)
    semantic.hpp     SemanticAnalyzer (نفر ۳)
src/
    scanner.cpp, parser.cpp, ast_dump.cpp, symbol.cpp, semantic.cpp
examples/
    semantic_demo.cpp    اتصال سرتاسری: فایل .mc ← Lexer ← Parser ← تحلیل معنایی
tests/
    symbol_tests.cpp, semantic_tests.cpp    تست‌های واحد روی درخت دستی
    integration/                            ورودی‌های سرتاسری نفر ۱
    semantic/                               برنامه‌های نمونهٔ معنایی (.mc)
docs/
    semantic_analysis.md    مستندات جدول نمادها و قواعد معنایی
    semantic_results.md     نتیجهٔ اجرای سرتاسری نمونه‌ها
```

## پیش‌نیاز

کامپایلر `g++` با پشتیبانی از C++17 (مثلاً MinGW در ویندوز). دستورها از ریشهٔ مخزن اجرا می‌شوند.

## تست‌های واحد

```
g++ -std=c++17 -Iinclude src/symbol.cpp tests/symbol_tests.cpp -o symbol_tests.exe
symbol_tests.exe

g++ -std=c++17 -Iinclude src/symbol.cpp src/semantic.cpp tests/semantic_tests.cpp -o semantic_tests.exe
semantic_tests.exe
```

خروجی درست: `all symbol tests passed` و `all semantic tests passed`.

## اجرای سرتاسری روی یک فایل MiniC

```
g++ -std=c++17 -Iinclude src/scanner.cpp src/parser.cpp src/ast_dump.cpp src/symbol.cpp src/semantic.cpp examples/semantic_demo.cpp -o semantic_demo.exe
semantic_demo.exe tests/semantic/valid_all.mc
semantic_demo.exe tests/semantic/err_types.mc
```

افزودن `--ast` در انتها، درخت نحو را هم چاپ می‌کند:

```
semantic_demo.exe tests/semantic/valid_all.mc --ast
```

(در cmd ویندوز مسیرها را با `\` بنویسید، مثلاً `tests\semantic\valid_all.mc`.)

خروجی‌ها:

| وضعیت | خروجی |
|---|---|
| خطای واژگانی | `Lexical error: …` |
| خطای نحوی | `Syntax error at <line>:<column>: …` (تحلیل معنایی اجرا نمی‌شود) |
| خطای معنایی | `Semantic error at <line>:<column>: …` |
| بدون خطا | `Semantic analysis OK` |

## برنامه‌های نمونه

| فایل | محتوا | نتیجهٔ مورد انتظار |
|---|---|---|
| `tests/semantic/valid_all.mc` | سراسری، `final`، بازگشت، آرایه، `for`، `while`، `break`، منطقی | `Semantic analysis OK` |
| `tests/semantic/err_types.mc` | نوع در عبارت، انتساب و شرط `if` | ۳ خطا (خطوط ۴، ۵، ۶) |
| `tests/semantic/err_final_array.mc` | انتساب به `final`، اندیس `bool`، آرایه بدون اندیس | ۳ خطا (خطوط ۳، ۵، ۶) |
| `tests/semantic/err_call_return.mc` | `return` و فراخوانی نادرست | ۶ خطا (خطوط ۵، ۸، ۱۱ تا ۱۴) |
| `tests/semantic/err_scope_loop.mc` | تعریف دوباره، تعریف‌نشده، `break` بیرون حلقه | ۴ خطا (خطوط ۴، ۵، ۶، ۹) |

## استفاده در کد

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

پس از تحلیل موفق، هر گرهٔ عبارت دو فیلد دارد: `annotatedType` (`"int"`، `"bool"`، `"void"`) و `symbol` (اشاره‌گر به تعریف، با `static_cast<const minic::Symbol*>` خوانده می‌شود).

## مستندات بیشتر

جزئیات جدول نمادها، قواعد حوزه‌بندی، قواعد نوع، قالب و مکان خطا و تصمیم‌های طراحی در [`docs/semantic_analysis.md`](docs/semantic_analysis.md) آمده است.