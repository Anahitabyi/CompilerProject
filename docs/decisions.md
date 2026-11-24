&#x20; D1  print

&#x20;      print x;   print(x);   print(a + 1);   print("Hello");   -> all valid

&#x20;      "print(x)" is simply print + parenthesised Expr (no extra rule).

&#x20;      STRING\_LITERAL is a Primary only for the parser's convenience;

&#x20;      SEMANTIC rule: a string may appear ONLY as the direct argument

&#x20;      of print.   x = "a";   y = "a" + 1;   -> semantic errors.



&#x20;  D2  Bodies (same as the project grammar: body = any Statement)

&#x20;      if (c) x = 1;                valid

&#x20;      if (c) { x = 1; y = 2; }     valid

&#x20;      if (c) int x = 1;            valid syntax (x lives in an implicit

&#x20;                                   scope of the body and is invisible after)

&#x20;      if (a) if (b) x=1; else y=2; valid; else belongs to the NEAREST if

&#x20;      else if (...) {...}          valid ("elseif" as ONE keyword does not exist)

&#x20;      while / for bodies MUST be blocks (team rule, stricter than the

&#x20;      project grammar; relax by replacing Block with Statement).

&#x20;      Nested loops are fully supported:

&#x20;          for (int i=0;i<3;i++) { for (int j=0;j<3;j++) { ... } }

&#x20;      In the AST the body of if / else / while / for is always a Block

&#x20;      (wrap a single statement).



&#x20;  D3  ++ and -- : prefix AND postfix, usable as statements and in expressions

&#x20;      i++;   ++i;   a\[2]--;   y = x++;   z = ++i + 1;      valid

&#x20;      value of  i++  = OLD value, then i grows by one

&#x20;      value of  ++i  = NEW value (i grows first)

&#x20;          i = 5;  z = i++ + 1;  ->  z = 6, i = 6

&#x20;          i = 5;  z = ++i + 1;  ->  z = 7, i = 6

&#x20;      5++;   ++(a+b);   i++ ++;   ++i++;    semantic errors

&#x20;                                  (operand must be an int, non-final LValue)

&#x20;      Write  x - -y  with a space:  x--y  is scanned as  x -- y.

&#x20;      For-loop third part = any assignment or expression:

&#x20;          i++    --i    i = i + 2    a\[k] = a\[k] \* 2    f(i)



&#x20;  D4  Expression statements (as in the project: ExprStmt ::= Expr ";")

&#x20;      foo(1,2);   i++;   ++i;   valid

&#x20;      x + 1;   5;   parse OK (useless but legal; a warning is optional)

&#x20;      a + b = 3;   5 = x;   syntax error: "invalid assignment target"

&#x20;                            (left side of = must be IDENT or IDENT\[Expr])



&#x20;  D5  Arrays

&#x20;      int a\[3];   int a\[3] = {1,2,3};   bool f\[2] = {true,false};  valid

&#x20;      int a\[];  int a\[n];  int a\[2]\[3];     syntax error (size = literal)

&#x20;      int a\[3] = 5;    parses; SEMANTIC error: scalar value for an array

&#x20;      int x = {1,2};   parses; SEMANTIC error: list for a scalar variable

&#x20;      int a\[3] = {};  {1,2,};               syntax error

&#x20;      SEMANTIC: size > 0; list length <= size (proposal: shorter list

&#x20;      fills the rest with 0 / false; longer list is an error).

&#x20;      Arrays cannot be passed as parameters and cannot be final.



&#x20;  D6  final

&#x20;      final int MAX = 100;  valid       final int a\[3] = {...};  syntax error

&#x20;      final x;  (no initializer)        syntax error



&#x20;  D7  void

&#x20;      void f() {...}  valid     void x;  /  f(void x)  syntax error



&#x20;  D8  for header

&#x20;      for (;;) {...}  valid (all three parts optional)

&#x20;      for (int i = 0; i < 5; i++) {...}

&#x20;      for (i = 0; i < 5; i = i + 2) {...}

&#x20;      for (int i = 0, j = 1; ...)   syntax error

&#x20;      a variable declared in ForInit lives in a scope that wraps the

&#x20;      loop; using it after the loop is a semantic error.



&#x20;  D9  Precedence of unary operators (higher than \* / %)

&#x20;      not a == b   parses as  (not a) == b   (semantic error if a is int)

&#x20;      -x \* y       parses as  (-x) \* y

&#x20;      a < b < c    parses (left-assoc) but is a semantic error



&#x20;  D10 Top level contains only declarations and functions

&#x20;      start();  at file level   -> syntax error

&#x20;      int r = sum(1,2);  as a GLOBAL initializer: parses; whether it is

&#x20;      allowed is a SEMANTIC decision (proposal: global initializers must

&#x20;      be constant expressions).



&#x20;  D11 Only and / or / not are official. \&\& || ! are not supported.



&#x20;  D12 Functions cannot be nested. Local declarations may appear anywhere

&#x20;      inside a block; "use before declaration" is a semantic error.



