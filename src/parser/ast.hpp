#pragma once
#include <string>
#include <memory>
#include <utility>
#include <vector>

namespace merajs {

struct Node {
    virtual ~Node() = default;
};

struct Expr : Node {};
struct Statement : Node {};

using ExprPtr = std::shared_ptr<Expr>;
using StmtPtr = std::shared_ptr<Statement>;

struct Literal : Expr {
    std::string value;
    bool isString;

    Literal(std::string v, bool s)
        : value(std::move(v)), isString(s) {}
};

struct Variable : Expr {
    std::string name;

    explicit Variable(std::string n) : name(std::move(n)) {}
};

struct Unary : Expr {
    std::string op;
    ExprPtr operand;

    Unary(std::string o, ExprPtr e)
        : op(std::move(o)), operand(std::move(e)) {}
};

struct Binary : Expr {
    std::string op;
    ExprPtr left;
    ExprPtr right;

    Binary(std::string o, ExprPtr l, ExprPtr r)
        : op(std::move(o)), left(std::move(l)),
          right(std::move(r)) {}
};

struct Declaration : Statement {
    std::string name;
    ExprPtr value;

    Declaration(std::string n, ExprPtr v)
        : name(std::move(n)), value(std::move(v)) {}
};

struct Assignment : Statement {
    std::string name;
    ExprPtr value;

    Assignment(std::string n, ExprPtr v)
        : name(std::move(n)), value(std::move(v)) {}
};

struct Log : Statement {
    ExprPtr value;

    explicit Log(ExprPtr v) : value(std::move(v)) {}
};

struct IfStatement : Statement {
    ExprPtr condition;
    std::vector<StmtPtr> thenBody;
    std::vector<StmtPtr> elseBody;

    IfStatement(
        ExprPtr c,
        std::vector<StmtPtr> t,
        std::vector<StmtPtr> e
    ) : condition(std::move(c)),
        thenBody(std::move(t)),
        elseBody(std::move(e)) {}
};

struct WhileStatement : Statement {
    ExprPtr condition;
    std::vector<StmtPtr> body;

    WhileStatement(ExprPtr c, std::vector<StmtPtr> b)
        : condition(std::move(c)), body(std::move(b)) {}
};


struct ForStatement : Statement {
    StmtPtr initializer;
    ExprPtr condition;
    StmtPtr update;
    std::vector<StmtPtr> body;

    ForStatement(
        StmtPtr init,
        ExprPtr cond,
        StmtPtr upd,
        std::vector<StmtPtr> b
    ) : initializer(std::move(init)),
        condition(std::move(cond)),
        update(std::move(upd)),
        body(std::move(b)) {}
};

struct BreakStatement : Statement {};


struct ContinueStatement : Statement {};

}
