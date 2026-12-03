#include "minic/semantic.hpp"
#include <cstdio>
#include <memory>
using namespace minic;
static int failed = 0;
#define CHECK(c) do { if (!(c)) { std::printf("FAIL line %d: %s\n", __LINE__, #c); ++failed; } } while (0)

template <class T> static std::unique_ptr<T> at(std::unique_ptr<T> n, int line, int col) {
    n->line = line; n->column = col; return n;
}
static ExprPtr lit(int v) { auto l = std::make_unique<Literal>(); l->text = std::to_string(v); return at(std::move(l), 1, 1); }
static ExprPtr blit(bool v) {
    auto l = std::make_unique<Literal>(); l->litKind = Literal::Kind::Bool; l->text = v ? "true" : "false";
    return at(std::move(l), 1, 1);
}
static ExprPtr id(const char* n) { auto i = std::make_unique<Identifier>(); i->name = n; return at(std::move(i), 1, 1); }
static ExprPtr arr(const char* n, ExprPtr idx) {
    auto a = std::make_unique<ArrayAccess>(); a->name = n; a->index = std::move(idx); return at(std::move(a), 1, 1);
}
static ExprPtr bin(const char* op, ExprPtr l, ExprPtr r) {
    auto b = std::make_unique<BinaryExpr>(); b->op = op; b->left = std::move(l); b->right = std::move(r);
    return at(std::move(b), 1, 3);
}
static ExprPtr un(UnaryOp op, ExprPtr e) {
    auto u = std::make_unique<UnaryExpr>(); u->op = op; u->operand = std::move(e); return at(std::move(u), 1, 1);
}
static StmtPtr var(TypeKind t, const char* n, ExprPtr init = nullptr, int line = 1, int col = 1) {
    auto d = std::make_unique<VarDecl>(); d->type = t; d->name = n; d->init = std::move(init);
    return at(std::move(d), line, col);
}
static StmtPtr arrDecl(TypeKind t, const char* n, long long size, std::vector<ExprPtr> list = {}, bool hasList = false) {
    auto d = std::make_unique<VarDecl>(); d->type = t; d->name = n; d->isArray = true; d->arraySize = size;
    d->hasInitList = hasList; d->initList = std::move(list);
    return at(std::move(d), 1, 1);
}
static StmtPtr cnst(TypeKind t, const char* n, ExprPtr init) {
    auto d = std::make_unique<ConstDecl>(); d->type = t; d->name = n; d->init = std::move(init);
    return at(std::move(d), 1, 1);
}
static StmtPtr assign(ExprPtr target, ExprPtr value) {
    auto a = std::make_unique<AssignStmt>(); a->target = std::move(target); a->value = std::move(value);
    return at(std::move(a), 2, 1);
}
static void runBlock(SemanticAnalyzer& a, std::vector<StmtPtr> stmts) {
    Block b; b.stmts = std::move(stmts); a.analyzeNode(b);
}
static bool hasError(const SemanticAnalyzer& a, const char* sub) {
    for (auto& e : a.errors()) if (e.message.find(sub) != std::string::npos) return true;
    return false;
}
static void declare(SemanticAnalyzer& a, const char* n, const char* t, SymbolKind k = SymbolKind::Variable) {
    Symbol s; s.name = n; s.type = t; s.kind = k; a.symbols().declare(s);
}

int main() {
    { SemanticAnalyzer a;                       
      auto e1 = lit(2); auto e2 = blit(true);
      CHECK(a.typeOf(*e1) == "int" && e1->annotatedType == "int");
      CHECK(a.typeOf(*e2) == "bool"); }

    { SemanticAnalyzer a; auto e = bin(">", lit(2), lit(3));      // 2 > 3 -> bool
      CHECK(a.typeOf(*e) == "bool"); CHECK(a.errors().empty()); }

    { SemanticAnalyzer a; auto e = bin("+", lit(1), blit(true));  // 1 + true -> Error
      CHECK(a.typeOf(*e) == "error"); CHECK(a.errors().size() == 1);
      CHECK(hasError(a, "operator '+' requires 'int'"));
      CHECK(a.errors()[0].line == 1 && a.errors()[0].column == 3); }

    { SemanticAnalyzer a; auto e = bin("*", bin("+", lit(2), lit(3)), lit(4));  // (2+3)*4
      CHECK(a.typeOf(*e) == "int"); CHECK(a.errors().empty()); }

    { SemanticAnalyzer a; auto e = bin("and", bin("<", lit(1), lit(2)), un(UnaryOp::Not, blit(false)));
      CHECK(a.typeOf(*e) == "bool"); CHECK(a.errors().empty());
      auto bad = bin("or", lit(1), blit(true)); CHECK(a.typeOf(*bad) == "error"); }

    { SemanticAnalyzer a; auto e1 = bin("==", blit(true), blit(false)); CHECK(a.typeOf(*e1) == "bool");
      auto e2 = bin("==", lit(1), blit(true)); CHECK(a.typeOf(*e2) == "error");
      CHECK(hasError(a, "same type")); }

    { SemanticAnalyzer a; declare(a, "x", "int");               
      auto e = id("x");
      CHECK(a.typeOf(*e) == "int");
      auto* s = static_cast<const Symbol*>(e->symbol);
      CHECK(s && s == a.symbols().lookup("x")); }

    { SemanticAnalyzer a; auto e = id("zzz");                   
      CHECK(a.typeOf(*e) == "error"); CHECK(hasError(a, "undeclared identifier 'zzz'")); }

    { SemanticAnalyzer a; declare(a, "x", "int");             
      auto e = bin("+", bin("+", id("x"), id("nope")), lit(1));
      a.typeOf(*e); CHECK(a.errors().size() == 1); }

    { SemanticAnalyzer a; auto e = un(UnaryOp::Neg, blit(true));
      CHECK(a.typeOf(*e) == "error"); CHECK(hasError(a, "operator '-'")); }

    { SemanticAnalyzer a; auto e = lit(0); static_cast<Literal&>(*e).text = "99999999999";
      CHECK(a.typeOf(*e) == "error"); CHECK(hasError(a, "too large")); }

    { SemanticAnalyzer a;                                     
      auto e = un(UnaryOp::PostInc, lit(5)); CHECK(a.typeOf(*e) == "error"); CHECK(hasError(a, "must be a variable"));
      declare(a, "b", "bool"); auto e2 = un(UnaryOp::PreInc, id("b"));
      CHECK(a.typeOf(*e2) == "error"); CHECK(hasError(a, "requires 'int'")); }

    // ===== روز ۴ =====
    { SemanticAnalyzer a; std::vector<StmtPtr> v;               // bool x = 1;  Error
      v.push_back(var(TypeKind::Bool, "x", lit(1))); runBlock(a, std::move(v));
      CHECK(a.errors().size() == 1); CHECK(hasError(a, "cannot assign 'int' to 'bool'")); }

    { SemanticAnalyzer a; std::vector<StmtPtr> v;               // int x = 2 > 3;  Error
      v.push_back(var(TypeKind::Int, "x", bin(">", lit(2), lit(3)))); runBlock(a, std::move(v));
      CHECK(hasError(a, "cannot assign 'bool' to 'int'")); }

    { SemanticAnalyzer a; std::vector<StmtPtr> v;               // bool b = true; int y = b + 1;  Error
      v.push_back(var(TypeKind::Bool, "b", blit(true)));
      v.push_back(var(TypeKind::Int, "y", bin("+", id("b"), lit(1)))); runBlock(a, std::move(v));
      CHECK(hasError(a, "operator '+'")); }

    { SemanticAnalyzer a; std::vector<StmtPtr> v;               // int x = 10; x = 20;  True
      v.push_back(var(TypeKind::Int, "x", lit(10))); v.push_back(assign(id("x"), lit(20)));
      runBlock(a, std::move(v)); CHECK(a.errors().empty()); }

    { SemanticAnalyzer a; std::vector<StmtPtr> v;               // final int x = 10; x = 20;  Error
      v.push_back(cnst(TypeKind::Int, "x", lit(10))); v.push_back(assign(id("x"), lit(20)));
      runBlock(a, std::move(v));
      CHECK(a.errors().size() == 1); CHECK(hasError(a, "cannot assign to constant 'x'")); }

    { SemanticAnalyzer a; std::vector<StmtPtr> v;              
      v.push_back(var(TypeKind::Int, "x")); v.push_back(assign(id("x"), blit(true)));
      runBlock(a, std::move(v)); CHECK(hasError(a, "cannot assign 'bool' to 'int'")); }

    { SemanticAnalyzer a; std::vector<StmtPtr> v;               
      v.push_back(assign(id("q"), lit(1))); runBlock(a, std::move(v));
      CHECK(a.errors().size() == 1); CHECK(hasError(a, "undeclared identifier 'q'")); }

    { SemanticAnalyzer a; std::vector<StmtPtr> v;             
      v.push_back(var(TypeKind::Int, "x", nullptr, 1, 5)); v.push_back(var(TypeKind::Bool, "x", nullptr, 2, 5));
      runBlock(a, std::move(v));
      CHECK(a.errors().size() == 1); CHECK(hasError(a, "redefinition of 'x'")); CHECK(hasError(a, "1:5")); }

    { SemanticAnalyzer a; std::vector<StmtPtr> inner;           
      inner.push_back(var(TypeKind::Bool, "x", blit(true)));
      auto blk = std::make_unique<Block>(); blk->stmts = std::move(inner);
      std::vector<StmtPtr> v;
      v.push_back(var(TypeKind::Int, "x", lit(1))); v.push_back(std::move(blk));
      v.push_back(assign(id("x"), lit(5)));                    
      runBlock(a, std::move(v)); CHECK(a.errors().empty()); }

    { SemanticAnalyzer a; std::vector<StmtPtr> v;             
      v.push_back(var(TypeKind::Int, "x", id("x"))); runBlock(a, std::move(v));
      CHECK(hasError(a, "undeclared identifier 'x'")); }

    { SemanticAnalyzer a; std::vector<StmtPtr> v;               
      std::vector<ExprPtr> ok; ok.push_back(lit(1)); ok.push_back(lit(2)); ok.push_back(lit(3));
      v.push_back(arrDecl(TypeKind::Int, "a", 3, std::move(ok), true));
      v.push_back(assign(arr("a", lit(0)), lit(9)));
      runBlock(a, std::move(v)); CHECK(a.errors().empty());
      auto* s = a.symbols().lookup("a"); CHECK(s == nullptr); }  

    { SemanticAnalyzer a; std::vector<StmtPtr> v;            
      std::vector<ExprPtr> big; big.push_back(lit(1)); big.push_back(lit(2)); big.push_back(lit(3));
      v.push_back(arrDecl(TypeKind::Int, "a", 2, std::move(big), true));
      std::vector<ExprPtr> badT; badT.push_back(blit(true));
      v.push_back(arrDecl(TypeKind::Int, "b", 2, std::move(badT), true));
      v.push_back(assign(arr("a", blit(true)), lit(1)));
      v.push_back(assign(id("a"), lit(1)));
      runBlock(a, std::move(v));
      CHECK(hasError(a, "too many initializers")); CHECK(hasError(a, "cannot assign 'bool' to 'int'"));
      CHECK(hasError(a, "array index must be 'int'")); CHECK(hasError(a, "used without an index")); }

    { SemanticAnalyzer a; Program p;                            
      p.decls.push_back(var(TypeKind::Int, "g", bin("+", lit(1), lit(2))));
      p.decls.push_back(var(TypeKind::Int, "h", id("g")));     
      p.decls.push_back(cnst(TypeKind::Bool, "k", blit(true)));
      CHECK(!a.analyze(p)); CHECK(a.errors().size() == 1); CHECK(hasError(a, "constant expression"));
      CHECK(a.symbols().lookup("k")->isFinal()); }

    { SemanticAnalyzer a; auto e = SemanticError{4, 9, "cannot assign 'int' to 'bool'"};   
      CHECK(e.format() == "Semantic error at 4:9: cannot assign 'int' to 'bool'"); }

    std::printf(failed ? "%d FAILED\n" : "all semantic tests passed\n", failed);
    return failed != 0;
}