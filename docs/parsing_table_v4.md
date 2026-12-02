# MiniC v4 predictive parsing table

Grammar: `grammar_ll1-v4.bnf.txt`, commit `87a8deb`.

51 nonterminals, 401 populated cells. An omitted cell is a syntax error.

Conflict: `ElsePart` on `KW_ELSE`. In `if (a) if (b) print(1); else print(2);`, the v4 convention attaches `else` to the inner `if`. Both candidate productions appear below.

| Nonterminal | Lookahead | Production choices |
|---|---|---|
| `AddExpr` | `DEC` | `AddExpr -> MulExpr AddTail` |
| `AddExpr` | `IDENT` | `AddExpr -> MulExpr AddTail` |
| `AddExpr` | `INC` | `AddExpr -> MulExpr AddTail` |
| `AddExpr` | `INT_LITERAL` | `AddExpr -> MulExpr AddTail` |
| `AddExpr` | `KW_FALSE` | `AddExpr -> MulExpr AddTail` |
| `AddExpr` | `KW_NOT` | `AddExpr -> MulExpr AddTail` |
| `AddExpr` | `KW_TRUE` | `AddExpr -> MulExpr AddTail` |
| `AddExpr` | `LPAREN` | `AddExpr -> MulExpr AddTail` |
| `AddExpr` | `MINUS` | `AddExpr -> MulExpr AddTail` |
| `AddExpr` | `STRING_LITERAL` | `AddExpr -> MulExpr AddTail` |
| `AddOp` | `MINUS` | `AddOp -> MINUS` |
| `AddOp` | `PLUS` | `AddOp -> PLUS` |
| `AddTail` | `ASSIGN` | `AddTail -> eps` |
| `AddTail` | `COMMA` | `AddTail -> eps` |
| `AddTail` | `EQ` | `AddTail -> eps` |
| `AddTail` | `GE` | `AddTail -> eps` |
| `AddTail` | `GT` | `AddTail -> eps` |
| `AddTail` | `KW_AND` | `AddTail -> eps` |
| `AddTail` | `KW_OR` | `AddTail -> eps` |
| `AddTail` | `LE` | `AddTail -> eps` |
| `AddTail` | `LT` | `AddTail -> eps` |
| `AddTail` | `MINUS` | `AddTail -> AddOp MulExpr AddTail` |
| `AddTail` | `NE` | `AddTail -> eps` |
| `AddTail` | `PLUS` | `AddTail -> AddOp MulExpr AddTail` |
| `AddTail` | `RBRACE` | `AddTail -> eps` |
| `AddTail` | `RBRACK` | `AddTail -> eps` |
| `AddTail` | `RPAREN` | `AddTail -> eps` |
| `AddTail` | `SEMICOLON` | `AddTail -> eps` |
| `AndExpr` | `DEC` | `AndExpr -> EqExpr AndTail` |
| `AndExpr` | `IDENT` | `AndExpr -> EqExpr AndTail` |
| `AndExpr` | `INC` | `AndExpr -> EqExpr AndTail` |
| `AndExpr` | `INT_LITERAL` | `AndExpr -> EqExpr AndTail` |
| `AndExpr` | `KW_FALSE` | `AndExpr -> EqExpr AndTail` |
| `AndExpr` | `KW_NOT` | `AndExpr -> EqExpr AndTail` |
| `AndExpr` | `KW_TRUE` | `AndExpr -> EqExpr AndTail` |
| `AndExpr` | `LPAREN` | `AndExpr -> EqExpr AndTail` |
| `AndExpr` | `MINUS` | `AndExpr -> EqExpr AndTail` |
| `AndExpr` | `STRING_LITERAL` | `AndExpr -> EqExpr AndTail` |
| `AndTail` | `ASSIGN` | `AndTail -> eps` |
| `AndTail` | `COMMA` | `AndTail -> eps` |
| `AndTail` | `KW_AND` | `AndTail -> KW_AND EqExpr AndTail` |
| `AndTail` | `KW_OR` | `AndTail -> eps` |
| `AndTail` | `RBRACE` | `AndTail -> eps` |
| `AndTail` | `RBRACK` | `AndTail -> eps` |
| `AndTail` | `RPAREN` | `AndTail -> eps` |
| `AndTail` | `SEMICOLON` | `AndTail -> eps` |
| `ArgTail` | `COMMA` | `ArgTail -> COMMA Expr ArgTail` |
| `ArgTail` | `RBRACE` | `ArgTail -> eps` |
| `ArgTail` | `RPAREN` | `ArgTail -> eps` |
| `ArgsOpt` | `DEC` | `ArgsOpt -> Expr ArgTail` |
| `ArgsOpt` | `IDENT` | `ArgsOpt -> Expr ArgTail` |
| `ArgsOpt` | `INC` | `ArgsOpt -> Expr ArgTail` |
| `ArgsOpt` | `INT_LITERAL` | `ArgsOpt -> Expr ArgTail` |
| `ArgsOpt` | `KW_FALSE` | `ArgsOpt -> Expr ArgTail` |
| `ArgsOpt` | `KW_NOT` | `ArgsOpt -> Expr ArgTail` |
| `ArgsOpt` | `KW_TRUE` | `ArgsOpt -> Expr ArgTail` |
| `ArgsOpt` | `LPAREN` | `ArgsOpt -> Expr ArgTail` |
| `ArgsOpt` | `MINUS` | `ArgsOpt -> Expr ArgTail` |
| `ArgsOpt` | `RPAREN` | `ArgsOpt -> eps` |
| `ArgsOpt` | `STRING_LITERAL` | `ArgsOpt -> Expr ArgTail` |
| `ArrSize` | `ASSIGN` | `ArrSize -> eps` |
| `ArrSize` | `LBRACK` | `ArrSize -> LBRACK INT_LITERAL RBRACK` |
| `ArrSize` | `SEMICOLON` | `ArrSize -> eps` |
| `AssignTail` | `ASSIGN` | `AssignTail -> ASSIGN Expr` |
| `AssignTail` | `RPAREN` | `AssignTail -> eps` |
| `AssignTail` | `SEMICOLON` | `AssignTail -> eps` |
| `Block` | `LBRACE` | `Block -> LBRACE StmtList RBRACE` |
| `ElsePart` | `DEC` | `ElsePart -> eps` |
| `ElsePart` | `IDENT` | `ElsePart -> eps` |
| `ElsePart` | `INC` | `ElsePart -> eps` |
| `ElsePart` | `INT_LITERAL` | `ElsePart -> eps` |
| `ElsePart` | `KW_BOOL` | `ElsePart -> eps` |
| `ElsePart` | `KW_BREAK` | `ElsePart -> eps` |
| `ElsePart` | `KW_CONTINUE` | `ElsePart -> eps` |
| `ElsePart` | `KW_ELSE` | `ElsePart -> KW_ELSE Statement` / `ElsePart -> eps` |
| `ElsePart` | `KW_FALSE` | `ElsePart -> eps` |
| `ElsePart` | `KW_FINAL` | `ElsePart -> eps` |
| `ElsePart` | `KW_FOR` | `ElsePart -> eps` |
| `ElsePart` | `KW_IF` | `ElsePart -> eps` |
| `ElsePart` | `KW_INT` | `ElsePart -> eps` |
| `ElsePart` | `KW_NOT` | `ElsePart -> eps` |
| `ElsePart` | `KW_PRINT` | `ElsePart -> eps` |
| `ElsePart` | `KW_RETURN` | `ElsePart -> eps` |
| `ElsePart` | `KW_TRUE` | `ElsePart -> eps` |
| `ElsePart` | `KW_WHILE` | `ElsePart -> eps` |
| `ElsePart` | `LBRACE` | `ElsePart -> eps` |
| `ElsePart` | `LPAREN` | `ElsePart -> eps` |
| `ElsePart` | `MINUS` | `ElsePart -> eps` |
| `ElsePart` | `RBRACE` | `ElsePart -> eps` |
| `ElsePart` | `STRING_LITERAL` | `ElsePart -> eps` |
| `EqExpr` | `DEC` | `EqExpr -> RelExpr EqTail` |
| `EqExpr` | `IDENT` | `EqExpr -> RelExpr EqTail` |
| `EqExpr` | `INC` | `EqExpr -> RelExpr EqTail` |
| `EqExpr` | `INT_LITERAL` | `EqExpr -> RelExpr EqTail` |
| `EqExpr` | `KW_FALSE` | `EqExpr -> RelExpr EqTail` |
| `EqExpr` | `KW_NOT` | `EqExpr -> RelExpr EqTail` |
| `EqExpr` | `KW_TRUE` | `EqExpr -> RelExpr EqTail` |
| `EqExpr` | `LPAREN` | `EqExpr -> RelExpr EqTail` |
| `EqExpr` | `MINUS` | `EqExpr -> RelExpr EqTail` |
| `EqExpr` | `STRING_LITERAL` | `EqExpr -> RelExpr EqTail` |
| `EqOp` | `EQ` | `EqOp -> EQ` |
| `EqOp` | `NE` | `EqOp -> NE` |
| `EqTail` | `ASSIGN` | `EqTail -> eps` |
| `EqTail` | `COMMA` | `EqTail -> eps` |
| `EqTail` | `EQ` | `EqTail -> EqOp RelExpr EqTail` |
| `EqTail` | `KW_AND` | `EqTail -> eps` |
| `EqTail` | `KW_OR` | `EqTail -> eps` |
| `EqTail` | `NE` | `EqTail -> EqOp RelExpr EqTail` |
| `EqTail` | `RBRACE` | `EqTail -> eps` |
| `EqTail` | `RBRACK` | `EqTail -> eps` |
| `EqTail` | `RPAREN` | `EqTail -> eps` |
| `EqTail` | `SEMICOLON` | `EqTail -> eps` |
| `Expr` | `DEC` | `Expr -> OrExpr` |
| `Expr` | `IDENT` | `Expr -> OrExpr` |
| `Expr` | `INC` | `Expr -> OrExpr` |
| `Expr` | `INT_LITERAL` | `Expr -> OrExpr` |
| `Expr` | `KW_FALSE` | `Expr -> OrExpr` |
| `Expr` | `KW_NOT` | `Expr -> OrExpr` |
| `Expr` | `KW_TRUE` | `Expr -> OrExpr` |
| `Expr` | `LPAREN` | `Expr -> OrExpr` |
| `Expr` | `MINUS` | `Expr -> OrExpr` |
| `Expr` | `STRING_LITERAL` | `Expr -> OrExpr` |
| `ExprOrAssign` | `DEC` | `ExprOrAssign -> Expr AssignTail` |
| `ExprOrAssign` | `IDENT` | `ExprOrAssign -> Expr AssignTail` |
| `ExprOrAssign` | `INC` | `ExprOrAssign -> Expr AssignTail` |
| `ExprOrAssign` | `INT_LITERAL` | `ExprOrAssign -> Expr AssignTail` |
| `ExprOrAssign` | `KW_FALSE` | `ExprOrAssign -> Expr AssignTail` |
| `ExprOrAssign` | `KW_NOT` | `ExprOrAssign -> Expr AssignTail` |
| `ExprOrAssign` | `KW_TRUE` | `ExprOrAssign -> Expr AssignTail` |
| `ExprOrAssign` | `LPAREN` | `ExprOrAssign -> Expr AssignTail` |
| `ExprOrAssign` | `MINUS` | `ExprOrAssign -> Expr AssignTail` |
| `ExprOrAssign` | `STRING_LITERAL` | `ExprOrAssign -> Expr AssignTail` |
| `ForCond` | `DEC` | `ForCond -> Expr` |
| `ForCond` | `IDENT` | `ForCond -> Expr` |
| `ForCond` | `INC` | `ForCond -> Expr` |
| `ForCond` | `INT_LITERAL` | `ForCond -> Expr` |
| `ForCond` | `KW_FALSE` | `ForCond -> Expr` |
| `ForCond` | `KW_NOT` | `ForCond -> Expr` |
| `ForCond` | `KW_TRUE` | `ForCond -> Expr` |
| `ForCond` | `LPAREN` | `ForCond -> Expr` |
| `ForCond` | `MINUS` | `ForCond -> Expr` |
| `ForCond` | `SEMICOLON` | `ForCond -> eps` |
| `ForCond` | `STRING_LITERAL` | `ForCond -> Expr` |
| `ForInit` | `IDENT` | `ForInit -> IDENT LValueTail ASSIGN Expr` |
| `ForInit` | `KW_BOOL` | `ForInit -> Type IDENT InitOpt` |
| `ForInit` | `KW_INT` | `ForInit -> Type IDENT InitOpt` |
| `ForInit` | `SEMICOLON` | `ForInit -> eps` |
| `ForPost` | `DEC` | `ForPost -> ExprOrAssign` |
| `ForPost` | `IDENT` | `ForPost -> ExprOrAssign` |
| `ForPost` | `INC` | `ForPost -> ExprOrAssign` |
| `ForPost` | `INT_LITERAL` | `ForPost -> ExprOrAssign` |
| `ForPost` | `KW_FALSE` | `ForPost -> ExprOrAssign` |
| `ForPost` | `KW_NOT` | `ForPost -> ExprOrAssign` |
| `ForPost` | `KW_TRUE` | `ForPost -> ExprOrAssign` |
| `ForPost` | `LPAREN` | `ForPost -> ExprOrAssign` |
| `ForPost` | `MINUS` | `ForPost -> ExprOrAssign` |
| `ForPost` | `RPAREN` | `ForPost -> eps` |
| `ForPost` | `STRING_LITERAL` | `ForPost -> ExprOrAssign` |
| `ForStmt` | `KW_FOR` | `ForStmt -> KW_FOR LPAREN ForInit SEMICOLON ForCond SEMICOLON ForPost RPAREN Block` |
| `FuncRest` | `LPAREN` | `FuncRest -> LPAREN ParamsOpt RPAREN Block` |
| `IfStmt` | `KW_IF` | `IfStmt -> KW_IF LPAREN Expr RPAREN Statement ElsePart` |
| `Init` | `DEC` | `Init -> Expr` |
| `Init` | `IDENT` | `Init -> Expr` |
| `Init` | `INC` | `Init -> Expr` |
| `Init` | `INT_LITERAL` | `Init -> Expr` |
| `Init` | `KW_FALSE` | `Init -> Expr` |
| `Init` | `KW_NOT` | `Init -> Expr` |
| `Init` | `KW_TRUE` | `Init -> Expr` |
| `Init` | `LBRACE` | `Init -> LBRACE Expr ArgTail RBRACE` |
| `Init` | `LPAREN` | `Init -> Expr` |
| `Init` | `MINUS` | `Init -> Expr` |
| `Init` | `STRING_LITERAL` | `Init -> Expr` |
| `InitOpt` | `ASSIGN` | `InitOpt -> ASSIGN Expr` |
| `InitOpt` | `SEMICOLON` | `InitOpt -> eps` |
| `LValueTail` | `ASSIGN` | `LValueTail -> eps` |
| `LValueTail` | `LBRACK` | `LValueTail -> LBRACK Expr RBRACK` |
| `MulExpr` | `DEC` | `MulExpr -> UnaryExpr MulTail` |
| `MulExpr` | `IDENT` | `MulExpr -> UnaryExpr MulTail` |
| `MulExpr` | `INC` | `MulExpr -> UnaryExpr MulTail` |
| `MulExpr` | `INT_LITERAL` | `MulExpr -> UnaryExpr MulTail` |
| `MulExpr` | `KW_FALSE` | `MulExpr -> UnaryExpr MulTail` |
| `MulExpr` | `KW_NOT` | `MulExpr -> UnaryExpr MulTail` |
| `MulExpr` | `KW_TRUE` | `MulExpr -> UnaryExpr MulTail` |
| `MulExpr` | `LPAREN` | `MulExpr -> UnaryExpr MulTail` |
| `MulExpr` | `MINUS` | `MulExpr -> UnaryExpr MulTail` |
| `MulExpr` | `STRING_LITERAL` | `MulExpr -> UnaryExpr MulTail` |
| `MulOp` | `PERCENT` | `MulOp -> PERCENT` |
| `MulOp` | `SLASH` | `MulOp -> SLASH` |
| `MulOp` | `STAR` | `MulOp -> STAR` |
| `MulTail` | `ASSIGN` | `MulTail -> eps` |
| `MulTail` | `COMMA` | `MulTail -> eps` |
| `MulTail` | `EQ` | `MulTail -> eps` |
| `MulTail` | `GE` | `MulTail -> eps` |
| `MulTail` | `GT` | `MulTail -> eps` |
| `MulTail` | `KW_AND` | `MulTail -> eps` |
| `MulTail` | `KW_OR` | `MulTail -> eps` |
| `MulTail` | `LE` | `MulTail -> eps` |
| `MulTail` | `LT` | `MulTail -> eps` |
| `MulTail` | `MINUS` | `MulTail -> eps` |
| `MulTail` | `NE` | `MulTail -> eps` |
| `MulTail` | `PERCENT` | `MulTail -> MulOp UnaryExpr MulTail` |
| `MulTail` | `PLUS` | `MulTail -> eps` |
| `MulTail` | `RBRACE` | `MulTail -> eps` |
| `MulTail` | `RBRACK` | `MulTail -> eps` |
| `MulTail` | `RPAREN` | `MulTail -> eps` |
| `MulTail` | `SEMICOLON` | `MulTail -> eps` |
| `MulTail` | `SLASH` | `MulTail -> MulOp UnaryExpr MulTail` |
| `MulTail` | `STAR` | `MulTail -> MulOp UnaryExpr MulTail` |
| `OrExpr` | `DEC` | `OrExpr -> AndExpr OrTail` |
| `OrExpr` | `IDENT` | `OrExpr -> AndExpr OrTail` |
| `OrExpr` | `INC` | `OrExpr -> AndExpr OrTail` |
| `OrExpr` | `INT_LITERAL` | `OrExpr -> AndExpr OrTail` |
| `OrExpr` | `KW_FALSE` | `OrExpr -> AndExpr OrTail` |
| `OrExpr` | `KW_NOT` | `OrExpr -> AndExpr OrTail` |
| `OrExpr` | `KW_TRUE` | `OrExpr -> AndExpr OrTail` |
| `OrExpr` | `LPAREN` | `OrExpr -> AndExpr OrTail` |
| `OrExpr` | `MINUS` | `OrExpr -> AndExpr OrTail` |
| `OrExpr` | `STRING_LITERAL` | `OrExpr -> AndExpr OrTail` |
| `OrTail` | `ASSIGN` | `OrTail -> eps` |
| `OrTail` | `COMMA` | `OrTail -> eps` |
| `OrTail` | `KW_OR` | `OrTail -> KW_OR AndExpr OrTail` |
| `OrTail` | `RBRACE` | `OrTail -> eps` |
| `OrTail` | `RBRACK` | `OrTail -> eps` |
| `OrTail` | `RPAREN` | `OrTail -> eps` |
| `OrTail` | `SEMICOLON` | `OrTail -> eps` |
| `Param` | `KW_BOOL` | `Param -> Type IDENT` |
| `Param` | `KW_INT` | `Param -> Type IDENT` |
| `ParamTail` | `COMMA` | `ParamTail -> COMMA Param ParamTail` |
| `ParamTail` | `RPAREN` | `ParamTail -> eps` |
| `ParamsOpt` | `KW_BOOL` | `ParamsOpt -> Param ParamTail` |
| `ParamsOpt` | `KW_INT` | `ParamsOpt -> Param ParamTail` |
| `ParamsOpt` | `RPAREN` | `ParamsOpt -> eps` |
| `PostfixExpr` | `IDENT` | `PostfixExpr -> Primary PostfixOpt` |
| `PostfixExpr` | `INT_LITERAL` | `PostfixExpr -> Primary PostfixOpt` |
| `PostfixExpr` | `KW_FALSE` | `PostfixExpr -> Primary PostfixOpt` |
| `PostfixExpr` | `KW_TRUE` | `PostfixExpr -> Primary PostfixOpt` |
| `PostfixExpr` | `LPAREN` | `PostfixExpr -> Primary PostfixOpt` |
| `PostfixExpr` | `STRING_LITERAL` | `PostfixExpr -> Primary PostfixOpt` |
| `PostfixOpt` | `ASSIGN` | `PostfixOpt -> eps` |
| `PostfixOpt` | `COMMA` | `PostfixOpt -> eps` |
| `PostfixOpt` | `DEC` | `PostfixOpt -> DEC` |
| `PostfixOpt` | `EQ` | `PostfixOpt -> eps` |
| `PostfixOpt` | `GE` | `PostfixOpt -> eps` |
| `PostfixOpt` | `GT` | `PostfixOpt -> eps` |
| `PostfixOpt` | `INC` | `PostfixOpt -> INC` |
| `PostfixOpt` | `KW_AND` | `PostfixOpt -> eps` |
| `PostfixOpt` | `KW_OR` | `PostfixOpt -> eps` |
| `PostfixOpt` | `LE` | `PostfixOpt -> eps` |
| `PostfixOpt` | `LT` | `PostfixOpt -> eps` |
| `PostfixOpt` | `MINUS` | `PostfixOpt -> eps` |
| `PostfixOpt` | `NE` | `PostfixOpt -> eps` |
| `PostfixOpt` | `PERCENT` | `PostfixOpt -> eps` |
| `PostfixOpt` | `PLUS` | `PostfixOpt -> eps` |
| `PostfixOpt` | `RBRACE` | `PostfixOpt -> eps` |
| `PostfixOpt` | `RBRACK` | `PostfixOpt -> eps` |
| `PostfixOpt` | `RPAREN` | `PostfixOpt -> eps` |
| `PostfixOpt` | `SEMICOLON` | `PostfixOpt -> eps` |
| `PostfixOpt` | `SLASH` | `PostfixOpt -> eps` |
| `PostfixOpt` | `STAR` | `PostfixOpt -> eps` |
| `Primary` | `IDENT` | `Primary -> IDENT PrimaryRest` |
| `Primary` | `INT_LITERAL` | `Primary -> INT_LITERAL` |
| `Primary` | `KW_FALSE` | `Primary -> KW_FALSE` |
| `Primary` | `KW_TRUE` | `Primary -> KW_TRUE` |
| `Primary` | `LPAREN` | `Primary -> LPAREN Expr RPAREN` |
| `Primary` | `STRING_LITERAL` | `Primary -> STRING_LITERAL` |
| `PrimaryRest` | `ASSIGN` | `PrimaryRest -> eps` |
| `PrimaryRest` | `COMMA` | `PrimaryRest -> eps` |
| `PrimaryRest` | `DEC` | `PrimaryRest -> eps` |
| `PrimaryRest` | `EQ` | `PrimaryRest -> eps` |
| `PrimaryRest` | `GE` | `PrimaryRest -> eps` |
| `PrimaryRest` | `GT` | `PrimaryRest -> eps` |
| `PrimaryRest` | `INC` | `PrimaryRest -> eps` |
| `PrimaryRest` | `KW_AND` | `PrimaryRest -> eps` |
| `PrimaryRest` | `KW_OR` | `PrimaryRest -> eps` |
| `PrimaryRest` | `LBRACK` | `PrimaryRest -> LBRACK Expr RBRACK` |
| `PrimaryRest` | `LE` | `PrimaryRest -> eps` |
| `PrimaryRest` | `LPAREN` | `PrimaryRest -> LPAREN ArgsOpt RPAREN` |
| `PrimaryRest` | `LT` | `PrimaryRest -> eps` |
| `PrimaryRest` | `MINUS` | `PrimaryRest -> eps` |
| `PrimaryRest` | `NE` | `PrimaryRest -> eps` |
| `PrimaryRest` | `PERCENT` | `PrimaryRest -> eps` |
| `PrimaryRest` | `PLUS` | `PrimaryRest -> eps` |
| `PrimaryRest` | `RBRACE` | `PrimaryRest -> eps` |
| `PrimaryRest` | `RBRACK` | `PrimaryRest -> eps` |
| `PrimaryRest` | `RPAREN` | `PrimaryRest -> eps` |
| `PrimaryRest` | `SEMICOLON` | `PrimaryRest -> eps` |
| `PrimaryRest` | `SLASH` | `PrimaryRest -> eps` |
| `PrimaryRest` | `STAR` | `PrimaryRest -> eps` |
| `Program` | `EOF` | `Program -> EOF` |
| `Program` | `KW_BOOL` | `Program -> TopDecl Program` |
| `Program` | `KW_FINAL` | `Program -> TopDecl Program` |
| `Program` | `KW_INT` | `Program -> TopDecl Program` |
| `Program` | `KW_VOID` | `Program -> TopDecl Program` |
| `RelExpr` | `DEC` | `RelExpr -> AddExpr RelTail` |
| `RelExpr` | `IDENT` | `RelExpr -> AddExpr RelTail` |
| `RelExpr` | `INC` | `RelExpr -> AddExpr RelTail` |
| `RelExpr` | `INT_LITERAL` | `RelExpr -> AddExpr RelTail` |
| `RelExpr` | `KW_FALSE` | `RelExpr -> AddExpr RelTail` |
| `RelExpr` | `KW_NOT` | `RelExpr -> AddExpr RelTail` |
| `RelExpr` | `KW_TRUE` | `RelExpr -> AddExpr RelTail` |
| `RelExpr` | `LPAREN` | `RelExpr -> AddExpr RelTail` |
| `RelExpr` | `MINUS` | `RelExpr -> AddExpr RelTail` |
| `RelExpr` | `STRING_LITERAL` | `RelExpr -> AddExpr RelTail` |
| `RelOp` | `GE` | `RelOp -> GE` |
| `RelOp` | `GT` | `RelOp -> GT` |
| `RelOp` | `LE` | `RelOp -> LE` |
| `RelOp` | `LT` | `RelOp -> LT` |
| `RelTail` | `ASSIGN` | `RelTail -> eps` |
| `RelTail` | `COMMA` | `RelTail -> eps` |
| `RelTail` | `EQ` | `RelTail -> eps` |
| `RelTail` | `GE` | `RelTail -> RelOp AddExpr RelTail` |
| `RelTail` | `GT` | `RelTail -> RelOp AddExpr RelTail` |
| `RelTail` | `KW_AND` | `RelTail -> eps` |
| `RelTail` | `KW_OR` | `RelTail -> eps` |
| `RelTail` | `LE` | `RelTail -> RelOp AddExpr RelTail` |
| `RelTail` | `LT` | `RelTail -> RelOp AddExpr RelTail` |
| `RelTail` | `NE` | `RelTail -> eps` |
| `RelTail` | `RBRACE` | `RelTail -> eps` |
| `RelTail` | `RBRACK` | `RelTail -> eps` |
| `RelTail` | `RPAREN` | `RelTail -> eps` |
| `RelTail` | `SEMICOLON` | `RelTail -> eps` |
| `ReturnVal` | `DEC` | `ReturnVal -> Expr` |
| `ReturnVal` | `IDENT` | `ReturnVal -> Expr` |
| `ReturnVal` | `INC` | `ReturnVal -> Expr` |
| `ReturnVal` | `INT_LITERAL` | `ReturnVal -> Expr` |
| `ReturnVal` | `KW_FALSE` | `ReturnVal -> Expr` |
| `ReturnVal` | `KW_NOT` | `ReturnVal -> Expr` |
| `ReturnVal` | `KW_TRUE` | `ReturnVal -> Expr` |
| `ReturnVal` | `LPAREN` | `ReturnVal -> Expr` |
| `ReturnVal` | `MINUS` | `ReturnVal -> Expr` |
| `ReturnVal` | `SEMICOLON` | `ReturnVal -> eps` |
| `ReturnVal` | `STRING_LITERAL` | `ReturnVal -> Expr` |
| `Statement` | `DEC` | `Statement -> ExprOrAssign SEMICOLON` |
| `Statement` | `IDENT` | `Statement -> ExprOrAssign SEMICOLON` |
| `Statement` | `INC` | `Statement -> ExprOrAssign SEMICOLON` |
| `Statement` | `INT_LITERAL` | `Statement -> ExprOrAssign SEMICOLON` |
| `Statement` | `KW_BOOL` | `Statement -> Type IDENT VarRest` |
| `Statement` | `KW_BREAK` | `Statement -> KW_BREAK SEMICOLON` |
| `Statement` | `KW_CONTINUE` | `Statement -> KW_CONTINUE SEMICOLON` |
| `Statement` | `KW_FALSE` | `Statement -> ExprOrAssign SEMICOLON` |
| `Statement` | `KW_FINAL` | `Statement -> KW_FINAL Type IDENT ASSIGN Expr SEMICOLON` |
| `Statement` | `KW_FOR` | `Statement -> ForStmt` |
| `Statement` | `KW_IF` | `Statement -> IfStmt` |
| `Statement` | `KW_INT` | `Statement -> Type IDENT VarRest` |
| `Statement` | `KW_NOT` | `Statement -> ExprOrAssign SEMICOLON` |
| `Statement` | `KW_PRINT` | `Statement -> KW_PRINT Expr SEMICOLON` |
| `Statement` | `KW_RETURN` | `Statement -> KW_RETURN ReturnVal SEMICOLON` |
| `Statement` | `KW_TRUE` | `Statement -> ExprOrAssign SEMICOLON` |
| `Statement` | `KW_WHILE` | `Statement -> WhileStmt` |
| `Statement` | `LBRACE` | `Statement -> Block` |
| `Statement` | `LPAREN` | `Statement -> ExprOrAssign SEMICOLON` |
| `Statement` | `MINUS` | `Statement -> ExprOrAssign SEMICOLON` |
| `Statement` | `STRING_LITERAL` | `Statement -> ExprOrAssign SEMICOLON` |
| `StmtList` | `DEC` | `StmtList -> Statement StmtList` |
| `StmtList` | `IDENT` | `StmtList -> Statement StmtList` |
| `StmtList` | `INC` | `StmtList -> Statement StmtList` |
| `StmtList` | `INT_LITERAL` | `StmtList -> Statement StmtList` |
| `StmtList` | `KW_BOOL` | `StmtList -> Statement StmtList` |
| `StmtList` | `KW_BREAK` | `StmtList -> Statement StmtList` |
| `StmtList` | `KW_CONTINUE` | `StmtList -> Statement StmtList` |
| `StmtList` | `KW_FALSE` | `StmtList -> Statement StmtList` |
| `StmtList` | `KW_FINAL` | `StmtList -> Statement StmtList` |
| `StmtList` | `KW_FOR` | `StmtList -> Statement StmtList` |
| `StmtList` | `KW_IF` | `StmtList -> Statement StmtList` |
| `StmtList` | `KW_INT` | `StmtList -> Statement StmtList` |
| `StmtList` | `KW_NOT` | `StmtList -> Statement StmtList` |
| `StmtList` | `KW_PRINT` | `StmtList -> Statement StmtList` |
| `StmtList` | `KW_RETURN` | `StmtList -> Statement StmtList` |
| `StmtList` | `KW_TRUE` | `StmtList -> Statement StmtList` |
| `StmtList` | `KW_WHILE` | `StmtList -> Statement StmtList` |
| `StmtList` | `LBRACE` | `StmtList -> Statement StmtList` |
| `StmtList` | `LPAREN` | `StmtList -> Statement StmtList` |
| `StmtList` | `MINUS` | `StmtList -> Statement StmtList` |
| `StmtList` | `RBRACE` | `StmtList -> eps` |
| `StmtList` | `STRING_LITERAL` | `StmtList -> Statement StmtList` |
| `TopDecl` | `KW_BOOL` | `TopDecl -> Type IDENT TopRest` |
| `TopDecl` | `KW_FINAL` | `TopDecl -> KW_FINAL Type IDENT ASSIGN Expr SEMICOLON` |
| `TopDecl` | `KW_INT` | `TopDecl -> Type IDENT TopRest` |
| `TopDecl` | `KW_VOID` | `TopDecl -> KW_VOID IDENT FuncRest` |
| `TopRest` | `ASSIGN` | `TopRest -> VarRest` |
| `TopRest` | `LBRACK` | `TopRest -> VarRest` |
| `TopRest` | `LPAREN` | `TopRest -> FuncRest` |
| `TopRest` | `SEMICOLON` | `TopRest -> VarRest` |
| `Type` | `KW_BOOL` | `Type -> KW_BOOL` |
| `Type` | `KW_INT` | `Type -> KW_INT` |
| `UnaryExpr` | `DEC` | `UnaryExpr -> DEC UnaryExpr` |
| `UnaryExpr` | `IDENT` | `UnaryExpr -> PostfixExpr` |
| `UnaryExpr` | `INC` | `UnaryExpr -> INC UnaryExpr` |
| `UnaryExpr` | `INT_LITERAL` | `UnaryExpr -> PostfixExpr` |
| `UnaryExpr` | `KW_FALSE` | `UnaryExpr -> PostfixExpr` |
| `UnaryExpr` | `KW_NOT` | `UnaryExpr -> KW_NOT UnaryExpr` |
| `UnaryExpr` | `KW_TRUE` | `UnaryExpr -> PostfixExpr` |
| `UnaryExpr` | `LPAREN` | `UnaryExpr -> PostfixExpr` |
| `UnaryExpr` | `MINUS` | `UnaryExpr -> MINUS UnaryExpr` |
| `UnaryExpr` | `STRING_LITERAL` | `UnaryExpr -> PostfixExpr` |
| `VarInit` | `ASSIGN` | `VarInit -> ASSIGN Init` |
| `VarInit` | `SEMICOLON` | `VarInit -> eps` |
| `VarRest` | `ASSIGN` | `VarRest -> ArrSize VarInit SEMICOLON` |
| `VarRest` | `LBRACK` | `VarRest -> ArrSize VarInit SEMICOLON` |
| `VarRest` | `SEMICOLON` | `VarRest -> ArrSize VarInit SEMICOLON` |
| `WhileStmt` | `KW_WHILE` | `WhileStmt -> KW_WHILE LPAREN Expr RPAREN Block` |
