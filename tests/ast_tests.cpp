// Day 1: trees built BY HAND (no scanner, no parser) and checked through dump().
#include "minic/ast.hpp"
#include "test_util.hpp"

using namespace minic;
using testutil::expectEq;

// Hand-built tree of:   int x = 2;
static std::unique_ptr<Program> sampleProgram(Literal** literalOut = nullptr) {
    auto program = std::make_unique<Program>(1, 1);
    auto decl = std::make_unique<VarDecl>(1, 1, TypeKind::Int, "x", 1, 5);
    auto lit = Literal::Int(1, 9, 2);
    if (literalOut != nullptr) *literalOut = lit.get();
    decl->init = std::move(lit);
    program->decls.push_back(std::move(decl));
    return program;
}

int main() {
    // --- int x = 2;  (the shared sample of the team contract) ---
    auto program = sampleProgram();
    expectEq("compact dump", dump(*program), "(Program (VarDecl int x (Literal int 2)))");
    expectEq("positions", dump(*program, {true, false}),
             "(Program @1:1 (VarDecl int x @1:1 (Literal int 2 @1:9)))");
    expectEq("indented tree", dumpTree(*program),
             "Program\n"
             "`-- VarDecl int x\n"
             "    `-- Literal int 2\n");

    // name position is kept separately (used for "redefinition" errors)
    auto* decl = static_cast<VarDecl*>(program->decls[0].get());
    expectEq("name position", std::to_string(decl->nameLine) + ":" + std::to_string(decl->nameColumn), "1:5");

    // --- annotation slot: person 3 fills Expr::type ---
    Literal* lit = nullptr;
    auto annotated = sampleProgram(&lit);
    expectEq("type unknown before annotation", dump(*annotated, {false, true}),
             "(Program (VarDecl int x (Literal int 2)))");
    lit->type = TypeKind::Int;
    expectEq("type shown after annotation", dump(*annotated, {false, true}),
             "(Program (VarDecl int x (Literal int 2 :int)))");

    // --- no initializer:  bool b;  ---
    {
        auto p = std::make_unique<Program>();
        p->decls.push_back(std::make_unique<VarDecl>(1, 1, TypeKind::Bool, "b", 1, 6));
        expectEq("declaration without value", dump(*p), "(Program (VarDecl bool b))");
    }

    // --- array with initializer list:  int a[3] = {1, 2};  ---
    {
        auto p = std::make_unique<Program>();
        auto d = std::make_unique<VarDecl>(1, 1, TypeKind::Int, "a", 1, 5);
        d->isArray = true;
        d->arraySize = 3;
        auto list = std::make_unique<InitList>(1, 12);
        list->elements.push_back(Literal::Int(1, 13, 1));
        list->elements.push_back(Literal::Int(1, 16, 2));
        d->init = std::move(list);
        p->decls.push_back(std::move(d));
        expectEq("array with list", dump(*p),
                 "(Program (VarDecl int a[3] (InitList (Literal int 1) (Literal int 2))))");
    }

    // --- literals ---
    expectEq("bool literal", dump(*Literal::Bool(1, 1, true)), "(Literal bool true)");
    expectEq("string literal", dump(*Literal::String(1, 1, "hi")), "(Literal string \"hi\")");

    // --- expression  2 + 3 * 4  built by hand: root is +, right child is * ---
    {
        auto mul = std::make_unique<BinaryExpr>(1, 7, BinaryOp::Mul, Literal::Int(1, 5, 3), Literal::Int(1, 9, 4));
        auto add = std::make_unique<BinaryExpr>(1, 3, BinaryOp::Add, Literal::Int(1, 1, 2), std::move(mul));
        expectEq("2 + 3 * 4", dump(*add),
                 "(BinaryExpr + (Literal int 2) (BinaryExpr * (Literal int 3) (Literal int 4)))");
        expectEq("2 + 3 * 4 tree", dumpTree(*add),
                 "BinaryExpr +\n"
                 "|-- Literal int 2\n"
                 "`-- BinaryExpr *\n"
                 "    |-- Literal int 3\n"
                 "    `-- Literal int 4\n");
    }

    // --- other expression nodes ---
    {
        auto neg = std::make_unique<UnaryExpr>(1, 1, UnaryOp::Neg, std::make_unique<Identifier>(1, 2, "x"));
        expectEq("unary", dump(*neg), "(UnaryExpr neg (Identifier x))");
        CallExpr call(1, 1, "f");
        call.args.push_back(Literal::Int(1, 3, 1));
        call.args.push_back(std::make_unique<Identifier>(1, 6, "y"));
        expectEq("call", dump(call), "(CallExpr f (Literal int 1) (Identifier y))");
        ArrayAccess access(1, 1, "a", Literal::Int(1, 3, 0));
        expectEq("array access", dump(access), "(ArrayAccess a (Literal int 0))");
    }

    return testutil::finish();
}
