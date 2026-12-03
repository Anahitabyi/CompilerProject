# قرارداد AST میان Parser (نفر ۲) و تحلیل معنایی (نفر ۳)

نسخه: MiniC V10 · فایل‌های مرجع: `include/minic/ast.hpp`، `include/minic/parser.hpp`
گرامر: `MiniC\_V10\_Grammar.ebnf` (مرجع) و `MiniC\_V10\_Parser.bnf` (LL(1))

## ۱. نحوهٔ استفاده

```cpp
#include "minic/parser.hpp"

minic::ParseResult r = minic::parse(tokens);   // tokens = خروجی minic::scan
if (!r.errors.empty()) { /\* خطاهای نحوی را چاپ کن و تحلیل معنایی را اجرا نکن \*/ }
else { analyze(\*r.ast); }                      // r.ast از نوع std::unique\_ptr<Program>
```

* `Program` مالک کل درخت است (`std::unique\_ptr`). نفر ۳ فقط reference یا اشاره‌گر خام بگیرد و درخت را کپی یا move نکند.
* اگر `errors` خالی نیست، AST ناقص است (مثلاً `5 = x;` به‌صورت `ExprStmt` ساخته می‌شود). در این حالت تحلیل معنایی اجرا نشود.
* `Program::decls` به ترتیب فایل است و شامل `VarDecl`، `ConstDecl` و `FunctionDecl` است. هر گره با `node->kind` (`NodeKind`) قابل تشخیص است و با `static\_cast` به نوع واقعی تبدیل می‌شود.

## ۲. گره‌ها و فیلدها

همهٔ گره‌ها `line` و `column` (از ۱ شروع می‌شوند) دارند.

|گره|فیلدها|توضیح|
|-|-|-|
|`Program`|`decls`|سطح بالا فقط تعریف متغیر، ثابت و تابع|
|`VarDecl`|`type`, `name`, `isArray`, `arraySize`, `init`, `hasInitList`, `initList`|اگر `hasInitList` درست است `init` همیشه null است|
|`ConstDecl`|`type`, `name`, `init`|`init` همیشه پر است. آرایهٔ `final` وجود ندارد|
|`FunctionDecl`|`returnType`, `name`, `params`, `body`|`returnType`: int / bool / void|
|`Param`|`type`, `name`|فقط int یا bool|
|`Block`|`stmts`||
|`AssignStmt`|`target`, `value`|`target` همیشه `Identifier` یا `ArrayAccess` است|
|`ExprStmt`|`expr`|فراخوانی، `i++` و مانند آن|
|`IfStmt`|`cond`, `thenBranch`, `elseBranch`|هر دو شاخه هر `Stmt` ی هستند (لزوماً `Block` نه). `else if` = `IfStmt` در `elseBranch`|
|`WhileStmt`|`cond`, `body`|`body` هر `Stmt` ی است (`Block` فقط وقتی در متن آکولاد هست)|
|`ForStmt`|`init`, `cond`, `post`, `body`|`init`: `VarDecl` / `AssignStmt` / null. `cond`: ممکن است null (یعنی همیشه درست). `post`: `AssignStmt` (`i = e`)، `ExprStmt` حاوی `UnaryExpr` (`i++`، `i--`، `++i`، `--i`، `a\[k]++`) یا null؛ هیچ عبارت دیگری نمی‌آید. `body` هر `Stmt` ی است (مثل `WhileStmt`)|
|`ReturnStmt`|`value`|null برای `return;`|
|`PrintStmt`|`expr`||
|`BreakStmt`, `ContinueStmt`|-||
|`Literal`|`litKind` (Int / Bool / String), `text`|مقدار فقط متن lexeme است. رشته‌ها گیومه را هم دارند|
|`Identifier`|`name`||
|`ArrayAccess`|`name`, `index`||
|`CallExpr`|`name`, `args`||
|`UnaryExpr`|`op`, `operand`|`Neg`, `Not`, `PreInc`, `PreDec`, `PostInc`, `PostDec`|
|`BinaryExpr`|`op`, `left`, `right`|`op` رشتهٔ lexeme: `+ - \* / % < <= > >= == != and or`|

موقعیت گره‌ها (برای پیام‌های خطای معنایی):

* `BinaryExpr` و `UnaryExpr`: توکن خود عملگر.
* `VarDecl` و `FunctionDecl`: توکن نوع.
* `ConstDecl`: کلمهٔ `final`.
* `AssignStmt` و `ExprStmt`: اولین توکن دستور.
* `Identifier`، `Literal`، `CallExpr` و `ArrayAccess`: توکن شناسه یا لیترال.
* `Param`: توکن نوع.

## ۳. نکات شکل درخت

1. پرانتز گره نمی‌سازد: `(a + b) \* c` مستقیماً `BinaryExpr(\*, BinaryExpr(+, a, b), c)` است.
2. عملگرهای دودویی چپ‌شرکت‌پذیرند: `8 - 3 - 2` یعنی `(8 - 3) - 2`.
3. dangling else: `else` به نزدیک‌ترین `if` بدون `else` وصل است.
4. `final` فقط با `ConstDecl` نشان داده می‌شود.
5. بدنهٔ `if`، `else`، `while` و `for` هر Statementی است و در Block پیچیده نمی‌شود. ممکن است یک `VarDecl` هم باشد (`if (c) int x = 1;`، `while (c) int y = 2;`).
6. `print(x);` و `print x;` یک درخت دارند: `PrintStmt(x)`.
7. `-x` فقط `UnaryExpr(Neg)` است. لیترال منفی وجود ندارد.

## ۴. تضمین‌های parser (نفر ۳ دوباره بررسی نکند)

* سمت چپ `=` یک `Identifier` یا `ArrayAccess` است. موارد دیگر خطای نحوی `invalid assignment target` هستند.
* بعد از یک primary حداکثر یک `++` یا `--` پسوندی می‌آید.
* `void` فقط نوع بازگشتی است. آرایه پارامتر یا `final` نمی‌شود.
* اندازهٔ آرایه یک `INT\_LITERAL` است. `final` همیشه مقدار اولیه دارد.
* توابع تودرتو نداریم. بدنهٔ `if`/`else`/`while`/`for` همیشه وجود دارد (`while (c)` بدون دستور بعدی خطای نحوی است).
* در `for`، init حداکثر یک تعریف اسکالر (نه آرایه) یا یک انتساب است. گام (`post`) فقط `++`/`--` یا انتساب روی یک متغیر یا عنصر آرایه است.

## ۵. بررسی‌هایی که با نفر ۳ است

* تعریف قبل از استفاده، تعریف دوباره در یک حوزه، سایه‌اندازی مجاز در حوزهٔ تودرتو.
* حوزه‌ها:

  * بلوک جدید، پارامترهای تابع، و `for` (متغیر init فقط در همان `for` معتبر است).
  * بدنهٔ `if`، `else`، `while` و `for` که Block نیست حوزهٔ ضمنی دارد.
* `hasInitList`:

  * لیست برای اسکالر و مقدار اسکالر برای آرایه خطاست.
  * طول لیست حداکثر اندازهٔ آرایه است و کمبود با `0` یا `false` پر می‌شود.
  * اندازهٔ آرایه باید بزرگ‌تر از صفر باشد.
* نام آرایه بدون اندیس در عبارت خطاست.
* هدف `=`، `++` و `--` باید lvalue تغییرپذیر و غیر `final` باشد. برای `++`/`--` نوع `int` لازم است. `5++` و `++(a+b)` از parser می‌گذرند و باید خطای معنایی بدهند.
* رشتهٔ لیترال فقط مستقیماً در `print` مجاز است.
* `break` و `continue` فقط داخل حلقه.
* شرط‌های `if`، `while` و `for` باید `bool` باشند.
* مقدار اولیهٔ سراسری باید عبارت ثابت باشد.
* فراخوانی: وجود تابع، تعداد و نوع آرگومان‌ها، و اینکه نام یک تابع است.
* `return` با مقدار در تابع `void` و `return;` در تابع غیر `void` خطاست.
* نوع عملگرها: حسابی روی `int`، `and`/`or`/`not` روی `bool`، مقایسه‌ای روی `int` با نتیجهٔ `bool`، تساوی روی دو نوع یکسان.
* لیترال عددی بیش‌ازحد بزرگ را اگر نفر ۳ تبدیل می‌کند خودش خطا بدهد. اندازهٔ آرایه را parser تبدیل می‌کند و در این حالت `integer literal too large` گزارش می‌شود.

## ۶. حاشیه‌نویسی (نفر ۳ می‌نویسد)

روی هر `Expr`:

* `annotatedType`: رشتهٔ `"int"` / `"bool"` / `"void"` (قابل تغییر با توافق).
* `symbol`: اشاره‌گر به تعریف مربوط (برای `Identifier`، `ArrayAccess` و `CallExpr`). نوع Symbol را نفر ۳ تعریف می‌کند.

اگر فیلد دیگری لازم شد (مثلاً شمارهٔ حوزه)، در `ast.hpp` اضافه شود و تغییر در یک کامیت جدا ثبت و به نفر ۲ اطلاع داده شود.

## ۷. قالب خطا (برای هر سه مرحله)

```
<Phase> error at <line>:<column>: <message>
```

مثال‌ها:

```
Lexical error: Unexpected character at 1:11
Syntax error at 3:7: invalid assignment target
Semantic error at 4:9: cannot assign 'int' to 'bool'
```

خطاهای نحوی در `ParseResult::errors` به‌صورت `{line, column, message}` می‌آیند و برنامهٔ اصلی پیشوند `Syntax error at` را اضافه می‌کند.

## ۸. نمونه‌ها (برای تست دستی نفر ۳)

نمونهٔ ۱: `int x = 2;`

```
(Program (VarDecl int x 2))
```

نمونهٔ ۲: تابع بازگشتی

```c
int fact(int n) {
    if (n <= 1) { return 1; }
    return n \* fact(n - 1);
}
```

```
(Program (Func int fact (params (int n)) (Block (If (<= n 1) (Block (Return 1))) (Return (\* n (Call fact (- n 1)))))))
```

حاشیه‌نویسی مورد انتظار برای نمونهٔ ۲:

|گره|`annotatedType`|`symbol`|
|-|-|-|
|`n` در `n <= 1`|`int`|پارامتر `n`|
|`n <= 1`|`bool`|-|
|`fact(n - 1)`|`int`|تابع `fact`|
|`n \* fact(n - 1)`|`int`|-|

نمونهٔ ۳: dangling else

```
if (a) if (b) x = 1; else y = 2;
→ (If a (If b (Assign x 1) (Assign y 2)))
```

نمونهٔ ۴: خطای معنایی که parser می‌پذیرد

```
5++;   → (ExprStmt (post++ 5))   ← نفر ۳ باید رد کند
```

دستور تولید همین خروجی‌ها: `./minic\_cli.exe file.mc`

## ۹. تصمیم‌های باز (قبل از تحویل نهایی با نفر ۳ قطعی شود)

|موضوع|پیشنهاد فعلی|
|-|-|
|نوع `annotatedType`|رشته (`"int"`, `"bool"`, `"void"`)|
|حوزهٔ ضمنی بدنهٔ بدون آکولاد `if` / `else` / `while` / `for`|push قبل از بدنه، pop بعد از آن. در `for` حوزهٔ بدنه داخل حوزهٔ سرآیند است|
|لیست مقدار اولیهٔ بلندتر از آرایه|خطای معنایی|
|مقدار اولیهٔ سراسری|فقط عبارت ثابت (لیترال و عملگرها روی لیترال)|
|تبدیل مقدار `Literal` به عدد|با نفر ۳|



