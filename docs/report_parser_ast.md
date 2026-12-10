# گزارش مربوط به Parser، گرامر و AST

## 

## ۱. مشخصات زبان MiniC

### ۱.۱ انواع و کلمات کلیدی

|انواع|توضیح|
|-|-|
|`int`|عدد صحیح (بیشینهٔ لیترال `2147483647`)|
|`bool`|مقدار منطقی `true` / `false`|
|`void`|فقط نوع بازگشتی تابع|
|آرایه|یک‌بعدی از `int` یا `bool` با اندازهٔ لیترال|

کلمات کلیدی: `int bool void final if else while for return print true false and or not break continue`. حروف کوچک و بزرگ فرق دارند.

### ۱.۲ عملگرها (از بالاترین تا پایین‌ترین اولویت)

|سطح|عملگرها|شرکت‌پذیری|
|-|-|-|
|۱|`( )`|-|
|۲|`not` ، `-` یکانی ، `++` ، `--`|راست به چپ (پیشوندی)|
|۳|`\\\*` ، `/` ، `%`|چپ|
|۴|`+` ، `-`|چپ|
|۵|`<` ، `>` ، `<=` ، `>=`|چپ|
|۶|`==` ، `!=`|چپ|
|۷|`and`|چپ|
|۸|`or`|چپ|

انتساب (`=`) عملگر نیست و یک **دستور** است.

### ۱.۳ نحو ساختارها (با مثال)

```
int x;                      int x = 10;               final int K = 10;
bool b = true;              final bool B = false;
int a\\\[10];                  int a\\\[3] = {1, 2, 3};
x = x + 1;                  a\\\[i] = 5;                 i++;   --i;
if (c) s1; else s2;         while (c) s;              for (int i = 0; i < n; i++) s;
for (;;) { break; }         print x;                  print "hello";
return;                     return x + 1;
int f(int a, bool b) { ... }       void g() { ... }       f(1, true);
// تک‌خطی          /\\\* چندخطی \\\*/
```

کل برنامه فقط تعریف سراسری متغیر، ثابت و تابع است. تصمیم‌های ریز (دستور خالی، `for`، رشته، ...) در `grammar\\\_decisions.md` آمده‌اند.

\---

## ۲. روش پیاده‌سازی Parser

Parser به روش **پیمایش بازگشتی پیش‌بین (predictive recursive descent)** با یک توکن پیش‌نگر است و از صفر نوشته شده. برای هر گروه ناپایانه‌های گرامر LL(1) یک تابع وجود دارد و هر تابع با `at(نوع‌توکن)` بین تولیدها انتخاب می‌کند. این انتخاب‌ها همان سلول‌های جدول تجزیه‌اند. خود جدول به‌صورت ماتریس در برنامه ذخیره نشده؛ سند و مبنای درستی تصمیم‌هاست.

|ناپایانه‌های گرامر|تابع در `parser.cpp`|
|-|-|
|`Program`, `TopLevelDeclList`|`parseProgram` (حلقه)|
|`TopLevelDecl`, `TopRest`|`parseTopLevelDecl`|
|`VarRest`, `ArraySuffix`, `InitializerOpt`, `ArrayInit`, `ArrayInitTail`|`parseVarRest`|
|`ConstDecl`|`parseConstDecl`|
|`FuncRest`, `ParamListOpt`, `ParamList`, `ParamListTail`, `Param`|`parseFuncRest`, `parseParam`|
|`Block`, `StatementList`|`parseBlock` (حلقه)|
|`Statement`, `OtherStatement`, `BreakStmt`, `ContinueStmt`|`parseStatement`|
|`IfStatement`, `ElseOpt`|`parseIf`|
|`WhileStmt`|`parseWhile`|
|`ForStmt`, `ForInitOpt`, `ForInit`, `ForInitValueOpt`, `ExprOpt`|`parseFor`|
|`ForPostOpt`, `ForPost`, `PostTail`, `LValueTail`|`parseForPost`, `parseLValueAfterIdent`|
|`ReturnStmt`، `PrintStmt`|`parseReturn`، `parsePrint`|
|`ExprOrAssign`, `AssignTail`|`parseExprOrAssign`|
|`Expr`, `OrExpr` ... `MulExpr` و `\\\*Tail`ها|`parseExpr`, `parseOr`, `parseAnd`, `parseEq`, `parseRel`, `parseAdd`, `parseMul`|
|`UnaryExpr`|`parseUnary`|
|`PostfixExpr`, `PostfixOpt`|`parsePostfix`|
|`Primary`, `IdentifierTail`, `ArgListOpt`, `ArgList`, `ArgListTail`|`parsePrimary`|

Parser همزمان با تجزیه، درخت AST را می‌سازد و خروجی `ParseResult{ast, errors}` است. درخت همیشه ساخته می‌شود (در صورت خطا ناقص است).

\---

## ۳. حذف بازگشت چپ و فاکتورگیری چپ

گرامر اصلی مشخصات (EBNF) برای LL(1) مناسب نبود. دو تبدیل لازم شد.

### ۳.۱ حذف بازگشت چپ در عبارت‌ها

قاعدهٔ طبیعی `AddExpr → AddExpr "+" MulExpr | MulExpr` بازگشت چپ دارد و تابع بازگشتی متناظرش بی‌نهایت صدا می‌شود. با تبدیل استاندارد:

```
AddExpr     → MulExpr AddExprTail
AddExprTail → PLUS MulExpr AddExprTail | MINUS MulExpr AddExprTail | ε
```

همین الگو برای `or`، `and`، `==`/`!=`، `<`/`>`/`<=`/`>=` و `\\\*`/`/`/`%` تکرار شده است. ناپایانه `Tail` در کد به **حلقه** تبدیل می‌شود:

```cpp
ExprPtr parseAdd() {
    ExprPtr l = parseMul();
    while (atAny({"PLUS", "MINUS"})) { Token op = advance(); ExprPtr r = parseMul(); l = binary(op, l, r); }
    return l;
}
```

حلقه، درخت را **چپ‌شرکت‌پذیر** می‌سازد. رد پای `8 - 3 - 2`:

|گام|عمل|`l`|
|-|-|-|
|۱|`parseMul()` ← `8`|`8`|
|۲|دیدن `-`، خواندن `3`|`(- 8 3)`|
|۳|دیدن `-`، خواندن `2`|`(- (- 8 3) 2)`|
|۴|توکن بعدی `;` ← خروج از حلقه|`(- (- 8 3) 2)`|

اگر درخت راست‌شرکت‌پذیر ساخته می‌شد، `8 - (3 - 2)` را می‌داد که اشتباه است.

### ۳.۲ فاکتورگیری چپ

وقتی دو تولید با یک پیشوند مشترک شروع می‌شوند، با یک توکن پیش‌نگر نمی‌توان انتخاب کرد. پنج جا فاکتورگیری شد:

|قبل از فاکتورگیری|بعد|
|-|-|
|`VarDecl → Type IDENT ...` و `FunctionDecl → Type IDENT (...)`|`TopLevelDecl → Type IDENT TopRest`؛ `TopRest → VarRest \| FuncRest` (انتخاب با `(` یا `=`/`\\\[`/`;`)|
|`AssignStmt → IDENT ...` و `ExprStmt → IDENT ...`|`ExprOrAssign → Expr AssignTail`؛ `AssignTail → = Expr \| ε`|
|`Primary → IDENT \| IDENT(...) \| IDENT\\\[...]`|`Primary → IDENT IdentifierTail`|
|`ForPost → i++ \| i-- \| i = e` (هر سه با `IDENT`)|`ForPost → IDENT LValueTail PostTail`|
|`ForInit → Type IDENT \\\[= Expr] \| LValue = Expr`|شاخه با `Type` یا `IDENT`|

نکتهٔ ظریف `ExprOrAssign`: چون سمت چپ `=` اول به‌عنوان `Expr` خوانده می‌شود، `5 = x;` از تجزیه می‌گذرد. Parser بعد از دیدن `=` بررسی می‌کند که سمت چپ `Identifier` یا `ArrayAccess` باشد، وگرنه خطای `invalid assignment target` می‌دهد.

\---

## ۴. تنها تعارض جدول: `ElseOpt` روی `else`

با محاسبهٔ FIRST و FOLLOW:

```
IfStatement → KW\\\_IF ( Expr ) Statement ElseOpt
ElseOpt     → KW\\\_ELSE Statement | ε

FIRST(ElseOpt)  = { KW\\\_ELSE, ε }
FOLLOW(ElseOpt) ∋ KW\\\_ELSE         (چون Statement می‌تواند خودش به یک if بدون else ختم شود
                                   و بعد از آن else بیاید)
```

سلول `\\\[ElseOpt, KW\\\_ELSE]` دو تولید دارد (`KW\\\_ELSE Statement` و `ε`)، پس گرامر در این یک سلول LL(1) نیست. این همان dangling else است و در هر گرامر LL(1) که `if` بدون آکولاد را بپذیرد وجود دارد.

**راه‌حل (قاعدهٔ P1):** هر وقت `else` دیده شد، همیشه تولید اول برداشته می‌شود:

```cpp
n->thenBranch = parseStatement();
if (at("KW\\\_ELSE")) { advance(); n->elseBranch = parseStatement(); }   // greedy
```

چون `if` درونی زودتر به `else` می‌رسد، `else` به **نزدیک‌ترین `if` بدون `else`** وصل می‌شود، که همان معنای استاندارد زبان‌های C-مانند است.

```
if (a) if (b) x = 1; else y = 2;
→ (If a (If b (Assign x 1) (Assign y 2)))              else مال if (b)

if (a) { if (b) x = 1; } else y = 2;
→ (If a (Block (If b (Assign x 1))) (Assign y 2))      آکولاد: else مال if (a)


۵. بازیابی از خطای نحوی

Parser در \*\*حالت panic\*\* کار می‌کند تا چند خطا را در یک اجرا گزارش کند. قواعد در `grammar\\\_decisions.md` بند G16 آمده‌اند. این‌جا نتیجهٔ اجرا روی نمونه‌ها آمده است.

\*\*نمونه ۱: `)` جاافتاده\*\*

```

int main() {
if (10 > 5 {
print 1;
}
return 0;
}

```

```

Syntax error at 2:16: expected ')' after condition, found '{'

```

فقط \*\*یک\*\* خطا. Parser می‌داند بعد از `{` بدنه می‌آید، خطا را ثبت می‌کند و تجزیهٔ بدنه و `return 0;` را ادامه می‌دهد.

\*\*نمونه ۲: چند خطای مستقل در یک فایل\*\*

```

int main() {
int x = 10 +;          // ۱
if (x > 1 {            // ۲
print x            // ۳
}
int a\[2] = {1, 2,};    // ۴
return 0;
}

```

```

Syntax error at 2:17: expected an expression, found ';'
Syntax error at 3:15: expected ')' after condition, found '{'
Syntax error at 5:5: expected ';', found '}'
Syntax error at 6:22: expected an expression, found '}'

```

هر چهار خطا گزارش شد و `return 0;` در درخت ناقص باقی ماند.

\*\*سازوکارها:\*\*

|وضعیت|رفتار|
|-|-|
|خطا در یک دستور|`syncStatement`: تا `;` (مصرف می‌شود) یا `}` هم‌سطح یا کلمهٔ کلیدی شروع دستور. آکولادهای رد شده \*\*شمرده می‌شوند\*\* تا `}` داخلی بلوک بیرونی را نبندد|
|`)` جاافتاده قبل از `{`|ثبت خطا و ادامه بدون پرتاب استثنا|
|`;` جاافتاده قبل از خط بعد، `}` یا پایان فایل|ثبت خطا و ادامه (دستور بعدی از دست نمی‌رود)|
|`{` جاافتاده قبل از بدنهٔ تابع (وقتی دستور بعدی شروع می‌شود)|ثبت خطا و تجزیهٔ بدنه انگار `{` نوشته شده بود|
|خطا داخل `{ ... }` مقدار اولیهٔ آرایه|رد شدن تا `}` همان لیست|
|`else` بلافاصله بعد از دستور خراب|همان `else` رد می‌شود تا خطای دوم و گمراه‌کننده نسازد|
|خطای سطح تعریف|`syncTopLevel` تا پایان همان تعریف یا شروع تعریف بعدی|
|دو خطا در یک موقعیت|فقط یک بار گزارش می‌شود|

```

int f() {
return 1;
int g() {              // 3:6 unexpected '(': functions cannot be nested (is a '}' missing ...?)
return 2;
}                      // 6:1 expected '}', found end of file

```

\\---

## ۶. درخت نحو انتزاعی (AST)

### ۶.۱ گره‌ها

|دسته|گره‌ها|
|-|-|
|برنامه و تعریف‌ها|`Program`، `VarDecl`، `ConstDecl`، `FunctionDecl`، `Param`|
|دستورها|`Block`، `AssignStmt`، `ExprStmt`، `IfStmt`، `WhileStmt`، `ForStmt`، `ReturnStmt`، `PrintStmt`، `BreakStmt`، `ContinueStmt`|
|عبارت‌ها|`Literal`، `Identifier`، `ArrayAccess`، `CallExpr`، `UnaryExpr`، `BinaryExpr`|

هر گره `line` و `column` دارد. هر `Expr` دو فیلد برای تحلیل معنایی دارد: `annotatedType` و `symbol`. فهرست کامل فیلدها در `ast\\\_contract.md` است.

### ۶.۲ تصمیم‌های طراحی

\* \*\*پرانتز گره نمی‌سازد.\*\* `(a + b) \\\* c` مستقیم `\\\*(+(a,b), c)` است. AST «بدون جزئیات اضافی نحوی» است.
\* \*\*`else if` یک `IfStmt` در `elseBranch` است.\*\* گرهٔ جدا برای `else if` لازم نیست.
\* \*\*بدنهٔ `if/while/for` در Block پیچیده نمی‌شود،\*\* چون Block فقط وقتی در متن آکولاد هست ساخته می‌شود (حوزهٔ ضمنی با تحلیل معنایی است).
\* \*\*موقعیت گره دودویی/یکانی توکن عملگر است،\*\* تا پیام خطای معنایی به خود عملگر اشاره کند.
\* \*\*`++`/`--` یک `UnaryExpr` با چهار حالت\*\* (`PreInc`، `PreDec`، `PostInc`، `PostDec`) است و در `for` به‌صورت `ExprStmt` می‌آید.

### ۶.۳ نمونه درخت

```c
int c = a + b \\\* 2;
```

```
VarDecl  c : int
└── BinaryExpr  +
    ├── Identifier  a
    └── BinaryExpr  \\\*
        ├── Identifier  b
        └── Literal  2
```

```c
for (int i = 0; i < 3; i++) {
    if (i == 1) continue; else print i;
}
```

```
ForStmt
├── init : VarDecl  i = Literal 0
├── cond : BinaryExpr  <   (Identifier i, Literal 3)
├── post : ExprStmt ── UnaryExpr  post++  (Identifier i)
└── body : Block
          └── IfStmt
              ├── cond : BinaryExpr  ==   (Identifier i, Literal 1)
              ├── then : ContinueStmt
              └── else : PrintStmt ── Identifier i
```

### ۶.۴ AST حاشیه‌نویسی‌شده

خروجی `dump` بعد از تحلیل معنایی روی هر عبارت `:نوع` و روی شناسه، فراخوانی و اندیس `@خط:ستون` تعریف را اضافه می‌کند. برای برنامهٔ

```c
int main() {
    int a = 1; int b = 2;
    int c = a + b \\\* 2;
    return c;
}
```

```
بدون تحلیل معنایی:
(Program (Func int main (params) (Block (VarDecl int a 1) (VarDecl int b 2)
  (VarDecl int c (+ a (\\\* b 2))) (Return c))))

با تحلیل معنایی:
(Program (Func int main (params) (Block (VarDecl int a 1:int) (VarDecl int b 2:int)
  (VarDecl int c (+ a:int@2:5 (\\\* b:int@2:16 2:int):int):int) (Return c:int@3:5))))
```

: `b:int@2:16` یعنی `b` از نوع `int` است و در خط ۲ ستون ۱۶ تعریف شده. برچسب بعد از پرانتز بسته به **کل آن عبارت** تعلق دارد: `(\\\* b 2):int` نتیجهٔ ضرب است.

\---

## ۷. تست Parser و AST

دو فایل تست مستقل و بدون کتابخانهٔ خارجی:

|فایل|تعداد|محتوا|
|-|-|-|
|`tests/parser\\\_tests.cpp`|۸۶|برنامه‌های معتبر (شکل دقیق درخت، اولویت، شرکت‌پذیری، dangling else، فرم‌های `for`، آرایه، تابع) و خطاهای نحوی (تعداد خطا، موقعیت، پیام و ادامهٔ بازیابی)|
|`tests/ast\\\_tests.cpp`|۴۵|شکل و فیلدهای گره‌ها، موقعیت‌ها، حاشیه‌نویسی نوع، اتصال نماد (shadowing، پارامتر، ثابت، تابع، آرایه)، متن دقیق `dump`|

```bash
g++ -std=c++17 -Iinclude src/scanner.cpp src/parser.cpp src/ast\\\_dump.cpp tests/parser\\\_tests.cpp -o parser\\\_tests \\\&\\\& ./parser\\\_tests
g++ -std=c++17 -Iinclude src/scanner.cpp src/parser.cpp src/ast\\\_dump.cpp src/semantic.cpp src/symbol.cpp tests/ast\\\_tests.cpp -o ast\\\_tests \\\&\\\& ./ast\\\_tests
```

### نتیجهٔ مرحلهٔ نحوی روی تست‌های ورودی سراسری

|تست|ورودی|نتیجه|
|-|-|-|
|۱ تا ۷، ۱۴، ۲۴|برنامهٔ معتبر|۰ خطای نحوی، AST ساخته شد|
|۸|`;` جاافتاده|۱ خطا: `3:5 expected ';', found 'return'`|
|۹|`)` جاافتاده|۱ خطا: `2:16 expected ')' after condition, found '{'`|
|۱۰|`10 + \\\* 5`|۱ خطا: `2:18 expected an expression, found '\\\*'`|
|۱۱|`int sum(int a, int b {`|۱ خطا: `1:22 expected ')' after parameter list, found '{'`|
|۱۲|کاراکتر `@`|خطای واژگانی `2:16` (در Lexer، Parser اجرا نمی‌شود)|
|۱۳|`int 123abc = 10;`|۱ خطا: `2:9 expected identifier, found '123'` (حالت ۱ از دو حالت مجاز تست)|

\---

## ۸. محدودیت‌ها و تصمیم‌های شناخته‌شده

* دستور خالی (`;` تنها) در گرامر نیست. `for (;;) ;` و `if (x) {...};` خطای نحوی‌اند.
* لیست مقدار اولیهٔ آرایه حداقل یک عنصر دارد و کاما در انتها مجاز نیست. اندازهٔ آرایه الزامی است.
* تعریف آرایه در بخش اول `for` پشتیبانی نمی‌شود.
* انتساب عبارت نیست (`x = y = 3` و `if (x = 5)` خطاست).
* رشته فقط به‌عنوان لیترال برای `print` است.
* `}` جاافتادهٔ پایان تابع دو خطا می‌دهد (نمونهٔ بند ۵).

