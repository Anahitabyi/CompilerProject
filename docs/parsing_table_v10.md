# MiniC predictive parsing table

Grammar: `Grammer-Parser-V10.bnf`, commit `794186c`.

60 nonterminals, 427 populated cells.
Omitted cells indicate syntax errors.

- Conflict: `ElseOpt` on `KW_ELSE`.

| Nonterminal | Lookahead | Production choices |
|---|---|---|
| `AddExpr` | `DEC` | `AddExpr -> MulExpr AddExprTail` |
| `AddExpr` | `IDENT` | `AddExpr -> MulExpr AddExprTail` |
| `AddExpr` | `INC` | `AddExpr -> MulExpr AddExprTail` |
| `AddExpr` | `INT_LITERAL` | `AddExpr -> MulExpr AddExprTail` |
| `AddExpr` | `KW_FALSE` | `AddExpr -> MulExpr AddExprTail` |
| `AddExpr` | `KW_NOT` | `AddExpr -> MulExpr AddExprTail` |
| `AddExpr` | `KW_TRUE` | `AddExpr -> MulExpr AddExprTail` |
| `AddExpr` | `LPAREN` | `AddExpr -> MulExpr AddExprTail` |
| `AddExpr` | `MINUS` | `AddExpr -> MulExpr AddExprTail` |
| `AddExpr` | `STRING_LITERAL` | `AddExpr -> MulExpr AddExprTail` |
| `AddExprTail` | `ASSIGN` | `AddExprTail -> eps` |
| `AddExprTail` | `COMMA` | `AddExprTail -> eps` |
| `AddExprTail` | `EQ` | `AddExprTail -> eps` |
| `AddExprTail` | `GE` | `AddExprTail -> eps` |
| `AddExprTail` | `GT` | `AddExprTail -> eps` |
| `AddExprTail` | `KW_AND` | `AddExprTail -> eps` |
| `AddExprTail` | `KW_OR` | `AddExprTail -> eps` |
| `AddExprTail` | `LE` | `AddExprTail -> eps` |
| `AddExprTail` | `LT` | `AddExprTail -> eps` |
| `AddExprTail` | `MINUS` | `AddExprTail -> MINUS MulExpr AddExprTail` |
| `AddExprTail` | `NE` | `AddExprTail -> eps` |
| `AddExprTail` | `PLUS` | `AddExprTail -> PLUS MulExpr AddExprTail` |
| `AddExprTail` | `RBRACE` | `AddExprTail -> eps` |
| `AddExprTail` | `RBRACK` | `AddExprTail -> eps` |
| `AddExprTail` | `RPAREN` | `AddExprTail -> eps` |
| `AddExprTail` | `SEMICOLON` | `AddExprTail -> eps` |
| `AndExpr` | `DEC` | `AndExpr -> EqExpr AndExprTail` |
| `AndExpr` | `IDENT` | `AndExpr -> EqExpr AndExprTail` |
| `AndExpr` | `INC` | `AndExpr -> EqExpr AndExprTail` |
| `AndExpr` | `INT_LITERAL` | `AndExpr -> EqExpr AndExprTail` |
| `AndExpr` | `KW_FALSE` | `AndExpr -> EqExpr AndExprTail` |
| `AndExpr` | `KW_NOT` | `AndExpr -> EqExpr AndExprTail` |
| `AndExpr` | `KW_TRUE` | `AndExpr -> EqExpr AndExprTail` |
| `AndExpr` | `LPAREN` | `AndExpr -> EqExpr AndExprTail` |
| `AndExpr` | `MINUS` | `AndExpr -> EqExpr AndExprTail` |
| `AndExpr` | `STRING_LITERAL` | `AndExpr -> EqExpr AndExprTail` |
| `AndExprTail` | `ASSIGN` | `AndExprTail -> eps` |
| `AndExprTail` | `COMMA` | `AndExprTail -> eps` |
| `AndExprTail` | `KW_AND` | `AndExprTail -> KW_AND EqExpr AndExprTail` |
| `AndExprTail` | `KW_OR` | `AndExprTail -> eps` |
| `AndExprTail` | `RBRACE` | `AndExprTail -> eps` |
| `AndExprTail` | `RBRACK` | `AndExprTail -> eps` |
| `AndExprTail` | `RPAREN` | `AndExprTail -> eps` |
| `AndExprTail` | `SEMICOLON` | `AndExprTail -> eps` |
| `ArgList` | `DEC` | `ArgList -> Expr ArgListTail` |
| `ArgList` | `IDENT` | `ArgList -> Expr ArgListTail` |
| `ArgList` | `INC` | `ArgList -> Expr ArgListTail` |
| `ArgList` | `INT_LITERAL` | `ArgList -> Expr ArgListTail` |
| `ArgList` | `KW_FALSE` | `ArgList -> Expr ArgListTail` |
| `ArgList` | `KW_NOT` | `ArgList -> Expr ArgListTail` |
| `ArgList` | `KW_TRUE` | `ArgList -> Expr ArgListTail` |
| `ArgList` | `LPAREN` | `ArgList -> Expr ArgListTail` |
| `ArgList` | `MINUS` | `ArgList -> Expr ArgListTail` |
| `ArgList` | `STRING_LITERAL` | `ArgList -> Expr ArgListTail` |
| `ArgListOpt` | `DEC` | `ArgListOpt -> ArgList` |
| `ArgListOpt` | `IDENT` | `ArgListOpt -> ArgList` |
| `ArgListOpt` | `INC` | `ArgListOpt -> ArgList` |
| `ArgListOpt` | `INT_LITERAL` | `ArgListOpt -> ArgList` |
| `ArgListOpt` | `KW_FALSE` | `ArgListOpt -> ArgList` |
| `ArgListOpt` | `KW_NOT` | `ArgListOpt -> ArgList` |
| `ArgListOpt` | `KW_TRUE` | `ArgListOpt -> ArgList` |
| `ArgListOpt` | `LPAREN` | `ArgListOpt -> ArgList` |
| `ArgListOpt` | `MINUS` | `ArgListOpt -> ArgList` |
| `ArgListOpt` | `RPAREN` | `ArgListOpt -> eps` |
| `ArgListOpt` | `STRING_LITERAL` | `ArgListOpt -> ArgList` |
| `ArgListTail` | `COMMA` | `ArgListTail -> COMMA Expr ArgListTail` |
| `ArgListTail` | `RPAREN` | `ArgListTail -> eps` |
| `ArrayInit` | `LBRACE` | `ArrayInit -> LBRACE Expr ArrayInitTail RBRACE` |
| `ArrayInitTail` | `COMMA` | `ArrayInitTail -> COMMA Expr ArrayInitTail` |
| `ArrayInitTail` | `RBRACE` | `ArrayInitTail -> eps` |
| `ArraySuffix` | `ASSIGN` | `ArraySuffix -> eps` |
| `ArraySuffix` | `LBRACK` | `ArraySuffix -> LBRACK INT_LITERAL RBRACK` |
| `ArraySuffix` | `SEMICOLON` | `ArraySuffix -> eps` |
| `AssignTail` | `ASSIGN` | `AssignTail -> ASSIGN Expr` |
| `AssignTail` | `SEMICOLON` | `AssignTail -> eps` |
| `Block` | `LBRACE` | `Block -> LBRACE StatementList RBRACE` |
| `BreakStmt` | `KW_BREAK` | `BreakStmt -> KW_BREAK SEMICOLON` |
| `ConstDecl` | `KW_FINAL` | `ConstDecl -> KW_FINAL Type IDENT ASSIGN Expr SEMICOLON` |
| `ContinueStmt` | `KW_CONTINUE` | `ContinueStmt -> KW_CONTINUE SEMICOLON` |
| `ElseOpt` | `DEC` | `ElseOpt -> eps` |
| `ElseOpt` | `IDENT` | `ElseOpt -> eps` |
| `ElseOpt` | `INC` | `ElseOpt -> eps` |
| `ElseOpt` | `INT_LITERAL` | `ElseOpt -> eps` |
| `ElseOpt` | `KW_BOOL` | `ElseOpt -> eps` |
| `ElseOpt` | `KW_BREAK` | `ElseOpt -> eps` |
| `ElseOpt` | `KW_CONTINUE` | `ElseOpt -> eps` |
| `ElseOpt` | `KW_ELSE` | `ElseOpt -> KW_ELSE Statement` / `ElseOpt -> eps` |
| `ElseOpt` | `KW_FALSE` | `ElseOpt -> eps` |
| `ElseOpt` | `KW_FINAL` | `ElseOpt -> eps` |
| `ElseOpt` | `KW_FOR` | `ElseOpt -> eps` |
| `ElseOpt` | `KW_IF` | `ElseOpt -> eps` |
| `ElseOpt` | `KW_INT` | `ElseOpt -> eps` |
| `ElseOpt` | `KW_NOT` | `ElseOpt -> eps` |
| `ElseOpt` | `KW_PRINT` | `ElseOpt -> eps` |
| `ElseOpt` | `KW_RETURN` | `ElseOpt -> eps` |
| `ElseOpt` | `KW_TRUE` | `ElseOpt -> eps` |
| `ElseOpt` | `KW_WHILE` | `ElseOpt -> eps` |
| `ElseOpt` | `LBRACE` | `ElseOpt -> eps` |
| `ElseOpt` | `LPAREN` | `ElseOpt -> eps` |
| `ElseOpt` | `MINUS` | `ElseOpt -> eps` |
| `ElseOpt` | `RBRACE` | `ElseOpt -> eps` |
| `ElseOpt` | `STRING_LITERAL` | `ElseOpt -> eps` |
| `EqExpr` | `DEC` | `EqExpr -> RelExpr EqExprTail` |
| `EqExpr` | `IDENT` | `EqExpr -> RelExpr EqExprTail` |
| `EqExpr` | `INC` | `EqExpr -> RelExpr EqExprTail` |
| `EqExpr` | `INT_LITERAL` | `EqExpr -> RelExpr EqExprTail` |
| `EqExpr` | `KW_FALSE` | `EqExpr -> RelExpr EqExprTail` |
| `EqExpr` | `KW_NOT` | `EqExpr -> RelExpr EqExprTail` |
| `EqExpr` | `KW_TRUE` | `EqExpr -> RelExpr EqExprTail` |
| `EqExpr` | `LPAREN` | `EqExpr -> RelExpr EqExprTail` |
| `EqExpr` | `MINUS` | `EqExpr -> RelExpr EqExprTail` |
| `EqExpr` | `STRING_LITERAL` | `EqExpr -> RelExpr EqExprTail` |
| `EqExprTail` | `ASSIGN` | `EqExprTail -> eps` |
| `EqExprTail` | `COMMA` | `EqExprTail -> eps` |
| `EqExprTail` | `EQ` | `EqExprTail -> EQ RelExpr EqExprTail` |
| `EqExprTail` | `KW_AND` | `EqExprTail -> eps` |
| `EqExprTail` | `KW_OR` | `EqExprTail -> eps` |
| `EqExprTail` | `NE` | `EqExprTail -> NE RelExpr EqExprTail` |
| `EqExprTail` | `RBRACE` | `EqExprTail -> eps` |
| `EqExprTail` | `RBRACK` | `EqExprTail -> eps` |
| `EqExprTail` | `RPAREN` | `EqExprTail -> eps` |
| `EqExprTail` | `SEMICOLON` | `EqExprTail -> eps` |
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
| `ExprOpt` | `DEC` | `ExprOpt -> Expr` |
| `ExprOpt` | `IDENT` | `ExprOpt -> Expr` |
| `ExprOpt` | `INC` | `ExprOpt -> Expr` |
| `ExprOpt` | `INT_LITERAL` | `ExprOpt -> Expr` |
| `ExprOpt` | `KW_FALSE` | `ExprOpt -> Expr` |
| `ExprOpt` | `KW_NOT` | `ExprOpt -> Expr` |
| `ExprOpt` | `KW_TRUE` | `ExprOpt -> Expr` |
| `ExprOpt` | `LPAREN` | `ExprOpt -> Expr` |
| `ExprOpt` | `MINUS` | `ExprOpt -> Expr` |
| `ExprOpt` | `SEMICOLON` | `ExprOpt -> eps` |
| `ExprOpt` | `STRING_LITERAL` | `ExprOpt -> Expr` |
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
| `ForInit` | `IDENT` | `ForInit -> IDENT LValueTail ASSIGN Expr` |
| `ForInit` | `KW_BOOL` | `ForInit -> Type IDENT ForInitValueOpt` |
| `ForInit` | `KW_INT` | `ForInit -> Type IDENT ForInitValueOpt` |
| `ForInitOpt` | `IDENT` | `ForInitOpt -> ForInit` |
| `ForInitOpt` | `KW_BOOL` | `ForInitOpt -> ForInit` |
| `ForInitOpt` | `KW_INT` | `ForInitOpt -> ForInit` |
| `ForInitOpt` | `SEMICOLON` | `ForInitOpt -> eps` |
| `ForInitValueOpt` | `ASSIGN` | `ForInitValueOpt -> ASSIGN Expr` |
| `ForInitValueOpt` | `SEMICOLON` | `ForInitValueOpt -> eps` |
| `ForPost` | `DEC` | `ForPost -> DEC IDENT LValueTail` |
| `ForPost` | `IDENT` | `ForPost -> IDENT LValueTail PostTail` |
| `ForPost` | `INC` | `ForPost -> INC IDENT LValueTail` |
| `ForPostOpt` | `DEC` | `ForPostOpt -> ForPost` |
| `ForPostOpt` | `IDENT` | `ForPostOpt -> ForPost` |
| `ForPostOpt` | `INC` | `ForPostOpt -> ForPost` |
| `ForPostOpt` | `RPAREN` | `ForPostOpt -> eps` |
| `ForStmt` | `KW_FOR` | `ForStmt -> KW_FOR LPAREN ForInitOpt SEMICOLON ExprOpt SEMICOLON ForPostOpt RPAREN Statement` |
| `FuncRest` | `LPAREN` | `FuncRest -> LPAREN ParamListOpt RPAREN Block` |
| `IdentifierTail` | `ASSIGN` | `IdentifierTail -> eps` |
| `IdentifierTail` | `COMMA` | `IdentifierTail -> eps` |
| `IdentifierTail` | `DEC` | `IdentifierTail -> eps` |
| `IdentifierTail` | `EQ` | `IdentifierTail -> eps` |
| `IdentifierTail` | `GE` | `IdentifierTail -> eps` |
| `IdentifierTail` | `GT` | `IdentifierTail -> eps` |
| `IdentifierTail` | `INC` | `IdentifierTail -> eps` |
| `IdentifierTail` | `KW_AND` | `IdentifierTail -> eps` |
| `IdentifierTail` | `KW_OR` | `IdentifierTail -> eps` |
| `IdentifierTail` | `LBRACK` | `IdentifierTail -> LBRACK Expr RBRACK` |
| `IdentifierTail` | `LE` | `IdentifierTail -> eps` |
| `IdentifierTail` | `LPAREN` | `IdentifierTail -> LPAREN ArgListOpt RPAREN` |
| `IdentifierTail` | `LT` | `IdentifierTail -> eps` |
| `IdentifierTail` | `MINUS` | `IdentifierTail -> eps` |
| `IdentifierTail` | `NE` | `IdentifierTail -> eps` |
| `IdentifierTail` | `PERCENT` | `IdentifierTail -> eps` |
| `IdentifierTail` | `PLUS` | `IdentifierTail -> eps` |
| `IdentifierTail` | `RBRACE` | `IdentifierTail -> eps` |
| `IdentifierTail` | `RBRACK` | `IdentifierTail -> eps` |
| `IdentifierTail` | `RPAREN` | `IdentifierTail -> eps` |
| `IdentifierTail` | `SEMICOLON` | `IdentifierTail -> eps` |
| `IdentifierTail` | `SLASH` | `IdentifierTail -> eps` |
| `IdentifierTail` | `STAR` | `IdentifierTail -> eps` |
| `IfStatement` | `KW_IF` | `IfStatement -> KW_IF LPAREN Expr RPAREN Statement ElseOpt` |
| `Initializer` | `DEC` | `Initializer -> Expr` |
| `Initializer` | `IDENT` | `Initializer -> Expr` |
| `Initializer` | `INC` | `Initializer -> Expr` |
| `Initializer` | `INT_LITERAL` | `Initializer -> Expr` |
| `Initializer` | `KW_FALSE` | `Initializer -> Expr` |
| `Initializer` | `KW_NOT` | `Initializer -> Expr` |
| `Initializer` | `KW_TRUE` | `Initializer -> Expr` |
| `Initializer` | `LBRACE` | `Initializer -> ArrayInit` |
| `Initializer` | `LPAREN` | `Initializer -> Expr` |
| `Initializer` | `MINUS` | `Initializer -> Expr` |
| `Initializer` | `STRING_LITERAL` | `Initializer -> Expr` |
| `InitializerOpt` | `ASSIGN` | `InitializerOpt -> ASSIGN Initializer` |
| `InitializerOpt` | `SEMICOLON` | `InitializerOpt -> eps` |
| `LValueTail` | `ASSIGN` | `LValueTail -> eps` |
| `LValueTail` | `DEC` | `LValueTail -> eps` |
| `LValueTail` | `INC` | `LValueTail -> eps` |
| `LValueTail` | `LBRACK` | `LValueTail -> LBRACK Expr RBRACK` |
| `LValueTail` | `RPAREN` | `LValueTail -> eps` |
| `MulExpr` | `DEC` | `MulExpr -> UnaryExpr MulExprTail` |
| `MulExpr` | `IDENT` | `MulExpr -> UnaryExpr MulExprTail` |
| `MulExpr` | `INC` | `MulExpr -> UnaryExpr MulExprTail` |
| `MulExpr` | `INT_LITERAL` | `MulExpr -> UnaryExpr MulExprTail` |
| `MulExpr` | `KW_FALSE` | `MulExpr -> UnaryExpr MulExprTail` |
| `MulExpr` | `KW_NOT` | `MulExpr -> UnaryExpr MulExprTail` |
| `MulExpr` | `KW_TRUE` | `MulExpr -> UnaryExpr MulExprTail` |
| `MulExpr` | `LPAREN` | `MulExpr -> UnaryExpr MulExprTail` |
| `MulExpr` | `MINUS` | `MulExpr -> UnaryExpr MulExprTail` |
| `MulExpr` | `STRING_LITERAL` | `MulExpr -> UnaryExpr MulExprTail` |
| `MulExprTail` | `ASSIGN` | `MulExprTail -> eps` |
| `MulExprTail` | `COMMA` | `MulExprTail -> eps` |
| `MulExprTail` | `EQ` | `MulExprTail -> eps` |
| `MulExprTail` | `GE` | `MulExprTail -> eps` |
| `MulExprTail` | `GT` | `MulExprTail -> eps` |
| `MulExprTail` | `KW_AND` | `MulExprTail -> eps` |
| `MulExprTail` | `KW_OR` | `MulExprTail -> eps` |
| `MulExprTail` | `LE` | `MulExprTail -> eps` |
| `MulExprTail` | `LT` | `MulExprTail -> eps` |
| `MulExprTail` | `MINUS` | `MulExprTail -> eps` |
| `MulExprTail` | `NE` | `MulExprTail -> eps` |
| `MulExprTail` | `PERCENT` | `MulExprTail -> PERCENT UnaryExpr MulExprTail` |
| `MulExprTail` | `PLUS` | `MulExprTail -> eps` |
| `MulExprTail` | `RBRACE` | `MulExprTail -> eps` |
| `MulExprTail` | `RBRACK` | `MulExprTail -> eps` |
| `MulExprTail` | `RPAREN` | `MulExprTail -> eps` |
| `MulExprTail` | `SEMICOLON` | `MulExprTail -> eps` |
| `MulExprTail` | `SLASH` | `MulExprTail -> SLASH UnaryExpr MulExprTail` |
| `MulExprTail` | `STAR` | `MulExprTail -> STAR UnaryExpr MulExprTail` |
| `OrExpr` | `DEC` | `OrExpr -> AndExpr OrExprTail` |
| `OrExpr` | `IDENT` | `OrExpr -> AndExpr OrExprTail` |
| `OrExpr` | `INC` | `OrExpr -> AndExpr OrExprTail` |
| `OrExpr` | `INT_LITERAL` | `OrExpr -> AndExpr OrExprTail` |
| `OrExpr` | `KW_FALSE` | `OrExpr -> AndExpr OrExprTail` |
| `OrExpr` | `KW_NOT` | `OrExpr -> AndExpr OrExprTail` |
| `OrExpr` | `KW_TRUE` | `OrExpr -> AndExpr OrExprTail` |
| `OrExpr` | `LPAREN` | `OrExpr -> AndExpr OrExprTail` |
| `OrExpr` | `MINUS` | `OrExpr -> AndExpr OrExprTail` |
| `OrExpr` | `STRING_LITERAL` | `OrExpr -> AndExpr OrExprTail` |
| `OrExprTail` | `ASSIGN` | `OrExprTail -> eps` |
| `OrExprTail` | `COMMA` | `OrExprTail -> eps` |
| `OrExprTail` | `KW_OR` | `OrExprTail -> KW_OR AndExpr OrExprTail` |
| `OrExprTail` | `RBRACE` | `OrExprTail -> eps` |
| `OrExprTail` | `RBRACK` | `OrExprTail -> eps` |
| `OrExprTail` | `RPAREN` | `OrExprTail -> eps` |
| `OrExprTail` | `SEMICOLON` | `OrExprTail -> eps` |
| `OtherStatement` | `DEC` | `OtherStatement -> ExprOrAssign SEMICOLON` |
| `OtherStatement` | `IDENT` | `OtherStatement -> ExprOrAssign SEMICOLON` |
| `OtherStatement` | `INC` | `OtherStatement -> ExprOrAssign SEMICOLON` |
| `OtherStatement` | `INT_LITERAL` | `OtherStatement -> ExprOrAssign SEMICOLON` |
| `OtherStatement` | `KW_BOOL` | `OtherStatement -> Type IDENT VarRest` |
| `OtherStatement` | `KW_BREAK` | `OtherStatement -> BreakStmt` |
| `OtherStatement` | `KW_CONTINUE` | `OtherStatement -> ContinueStmt` |
| `OtherStatement` | `KW_FALSE` | `OtherStatement -> ExprOrAssign SEMICOLON` |
| `OtherStatement` | `KW_FINAL` | `OtherStatement -> ConstDecl` |
| `OtherStatement` | `KW_FOR` | `OtherStatement -> ForStmt` |
| `OtherStatement` | `KW_INT` | `OtherStatement -> Type IDENT VarRest` |
| `OtherStatement` | `KW_NOT` | `OtherStatement -> ExprOrAssign SEMICOLON` |
| `OtherStatement` | `KW_PRINT` | `OtherStatement -> PrintStmt` |
| `OtherStatement` | `KW_RETURN` | `OtherStatement -> ReturnStmt` |
| `OtherStatement` | `KW_TRUE` | `OtherStatement -> ExprOrAssign SEMICOLON` |
| `OtherStatement` | `KW_WHILE` | `OtherStatement -> WhileStmt` |
| `OtherStatement` | `LBRACE` | `OtherStatement -> Block` |
| `OtherStatement` | `LPAREN` | `OtherStatement -> ExprOrAssign SEMICOLON` |
| `OtherStatement` | `MINUS` | `OtherStatement -> ExprOrAssign SEMICOLON` |
| `OtherStatement` | `STRING_LITERAL` | `OtherStatement -> ExprOrAssign SEMICOLON` |
| `Param` | `KW_BOOL` | `Param -> Type IDENT` |
| `Param` | `KW_INT` | `Param -> Type IDENT` |
| `ParamList` | `KW_BOOL` | `ParamList -> Param ParamListTail` |
| `ParamList` | `KW_INT` | `ParamList -> Param ParamListTail` |
| `ParamListOpt` | `KW_BOOL` | `ParamListOpt -> ParamList` |
| `ParamListOpt` | `KW_INT` | `ParamListOpt -> ParamList` |
| `ParamListOpt` | `RPAREN` | `ParamListOpt -> eps` |
| `ParamListTail` | `COMMA` | `ParamListTail -> COMMA Param ParamListTail` |
| `ParamListTail` | `RPAREN` | `ParamListTail -> eps` |
| `PostTail` | `ASSIGN` | `PostTail -> ASSIGN Expr` |
| `PostTail` | `DEC` | `PostTail -> DEC` |
| `PostTail` | `INC` | `PostTail -> INC` |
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
| `Primary` | `IDENT` | `Primary -> IDENT IdentifierTail` |
| `Primary` | `INT_LITERAL` | `Primary -> INT_LITERAL` |
| `Primary` | `KW_FALSE` | `Primary -> KW_FALSE` |
| `Primary` | `KW_TRUE` | `Primary -> KW_TRUE` |
| `Primary` | `LPAREN` | `Primary -> LPAREN Expr RPAREN` |
| `Primary` | `STRING_LITERAL` | `Primary -> STRING_LITERAL` |
| `PrintStmt` | `KW_PRINT` | `PrintStmt -> KW_PRINT Expr SEMICOLON` |
| `Program` | `EOF` | `Program -> TopLevelDeclList EOF` |
| `Program` | `KW_BOOL` | `Program -> TopLevelDeclList EOF` |
| `Program` | `KW_FINAL` | `Program -> TopLevelDeclList EOF` |
| `Program` | `KW_INT` | `Program -> TopLevelDeclList EOF` |
| `Program` | `KW_VOID` | `Program -> TopLevelDeclList EOF` |
| `RelExpr` | `DEC` | `RelExpr -> AddExpr RelExprTail` |
| `RelExpr` | `IDENT` | `RelExpr -> AddExpr RelExprTail` |
| `RelExpr` | `INC` | `RelExpr -> AddExpr RelExprTail` |
| `RelExpr` | `INT_LITERAL` | `RelExpr -> AddExpr RelExprTail` |
| `RelExpr` | `KW_FALSE` | `RelExpr -> AddExpr RelExprTail` |
| `RelExpr` | `KW_NOT` | `RelExpr -> AddExpr RelExprTail` |
| `RelExpr` | `KW_TRUE` | `RelExpr -> AddExpr RelExprTail` |
| `RelExpr` | `LPAREN` | `RelExpr -> AddExpr RelExprTail` |
| `RelExpr` | `MINUS` | `RelExpr -> AddExpr RelExprTail` |
| `RelExpr` | `STRING_LITERAL` | `RelExpr -> AddExpr RelExprTail` |
| `RelExprTail` | `ASSIGN` | `RelExprTail -> eps` |
| `RelExprTail` | `COMMA` | `RelExprTail -> eps` |
| `RelExprTail` | `EQ` | `RelExprTail -> eps` |
| `RelExprTail` | `GE` | `RelExprTail -> GE AddExpr RelExprTail` |
| `RelExprTail` | `GT` | `RelExprTail -> GT AddExpr RelExprTail` |
| `RelExprTail` | `KW_AND` | `RelExprTail -> eps` |
| `RelExprTail` | `KW_OR` | `RelExprTail -> eps` |
| `RelExprTail` | `LE` | `RelExprTail -> LE AddExpr RelExprTail` |
| `RelExprTail` | `LT` | `RelExprTail -> LT AddExpr RelExprTail` |
| `RelExprTail` | `NE` | `RelExprTail -> eps` |
| `RelExprTail` | `RBRACE` | `RelExprTail -> eps` |
| `RelExprTail` | `RBRACK` | `RelExprTail -> eps` |
| `RelExprTail` | `RPAREN` | `RelExprTail -> eps` |
| `RelExprTail` | `SEMICOLON` | `RelExprTail -> eps` |
| `ReturnStmt` | `KW_RETURN` | `ReturnStmt -> KW_RETURN ExprOpt SEMICOLON` |
| `Statement` | `DEC` | `Statement -> OtherStatement` |
| `Statement` | `IDENT` | `Statement -> OtherStatement` |
| `Statement` | `INC` | `Statement -> OtherStatement` |
| `Statement` | `INT_LITERAL` | `Statement -> OtherStatement` |
| `Statement` | `KW_BOOL` | `Statement -> OtherStatement` |
| `Statement` | `KW_BREAK` | `Statement -> OtherStatement` |
| `Statement` | `KW_CONTINUE` | `Statement -> OtherStatement` |
| `Statement` | `KW_FALSE` | `Statement -> OtherStatement` |
| `Statement` | `KW_FINAL` | `Statement -> OtherStatement` |
| `Statement` | `KW_FOR` | `Statement -> OtherStatement` |
| `Statement` | `KW_IF` | `Statement -> IfStatement` |
| `Statement` | `KW_INT` | `Statement -> OtherStatement` |
| `Statement` | `KW_NOT` | `Statement -> OtherStatement` |
| `Statement` | `KW_PRINT` | `Statement -> OtherStatement` |
| `Statement` | `KW_RETURN` | `Statement -> OtherStatement` |
| `Statement` | `KW_TRUE` | `Statement -> OtherStatement` |
| `Statement` | `KW_WHILE` | `Statement -> OtherStatement` |
| `Statement` | `LBRACE` | `Statement -> OtherStatement` |
| `Statement` | `LPAREN` | `Statement -> OtherStatement` |
| `Statement` | `MINUS` | `Statement -> OtherStatement` |
| `Statement` | `STRING_LITERAL` | `Statement -> OtherStatement` |
| `StatementList` | `DEC` | `StatementList -> Statement StatementList` |
| `StatementList` | `IDENT` | `StatementList -> Statement StatementList` |
| `StatementList` | `INC` | `StatementList -> Statement StatementList` |
| `StatementList` | `INT_LITERAL` | `StatementList -> Statement StatementList` |
| `StatementList` | `KW_BOOL` | `StatementList -> Statement StatementList` |
| `StatementList` | `KW_BREAK` | `StatementList -> Statement StatementList` |
| `StatementList` | `KW_CONTINUE` | `StatementList -> Statement StatementList` |
| `StatementList` | `KW_FALSE` | `StatementList -> Statement StatementList` |
| `StatementList` | `KW_FINAL` | `StatementList -> Statement StatementList` |
| `StatementList` | `KW_FOR` | `StatementList -> Statement StatementList` |
| `StatementList` | `KW_IF` | `StatementList -> Statement StatementList` |
| `StatementList` | `KW_INT` | `StatementList -> Statement StatementList` |
| `StatementList` | `KW_NOT` | `StatementList -> Statement StatementList` |
| `StatementList` | `KW_PRINT` | `StatementList -> Statement StatementList` |
| `StatementList` | `KW_RETURN` | `StatementList -> Statement StatementList` |
| `StatementList` | `KW_TRUE` | `StatementList -> Statement StatementList` |
| `StatementList` | `KW_WHILE` | `StatementList -> Statement StatementList` |
| `StatementList` | `LBRACE` | `StatementList -> Statement StatementList` |
| `StatementList` | `LPAREN` | `StatementList -> Statement StatementList` |
| `StatementList` | `MINUS` | `StatementList -> Statement StatementList` |
| `StatementList` | `RBRACE` | `StatementList -> eps` |
| `StatementList` | `STRING_LITERAL` | `StatementList -> Statement StatementList` |
| `TopLevelDecl` | `KW_BOOL` | `TopLevelDecl -> Type IDENT TopRest` |
| `TopLevelDecl` | `KW_FINAL` | `TopLevelDecl -> ConstDecl` |
| `TopLevelDecl` | `KW_INT` | `TopLevelDecl -> Type IDENT TopRest` |
| `TopLevelDecl` | `KW_VOID` | `TopLevelDecl -> KW_VOID IDENT FuncRest` |
| `TopLevelDeclList` | `EOF` | `TopLevelDeclList -> eps` |
| `TopLevelDeclList` | `KW_BOOL` | `TopLevelDeclList -> TopLevelDecl TopLevelDeclList` |
| `TopLevelDeclList` | `KW_FINAL` | `TopLevelDeclList -> TopLevelDecl TopLevelDeclList` |
| `TopLevelDeclList` | `KW_INT` | `TopLevelDeclList -> TopLevelDecl TopLevelDeclList` |
| `TopLevelDeclList` | `KW_VOID` | `TopLevelDeclList -> TopLevelDecl TopLevelDeclList` |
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
| `VarRest` | `ASSIGN` | `VarRest -> ArraySuffix InitializerOpt SEMICOLON` |
| `VarRest` | `LBRACK` | `VarRest -> ArraySuffix InitializerOpt SEMICOLON` |
| `VarRest` | `SEMICOLON` | `VarRest -> ArraySuffix InitializerOpt SEMICOLON` |
| `WhileStmt` | `KW_WHILE` | `WhileStmt -> KW_WHILE LPAREN Expr RPAREN Statement` |
