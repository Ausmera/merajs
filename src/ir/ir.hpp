#pragma once
#include "../parser/ast.hpp"
#include <string>
#include <vector>
#include <memory>
#include <stdexcept>
#include <utility>

namespace merajs {

enum class Op {
    ConstNumber,
    ConstString,
    Load,
    Store,
    Add,
    Sub,
    Mul,
    Div,
    Neg,
    Print,
    BranchCompare,
    Jump,
    Label
};

struct Instruction {
    Op op;
    std::string result;
    std::string a;
    std::string b;
    std::string name;
    std::string value;
};

class IRGenerator {
    // first = continue target, second = break target
    std::vector<std::pair<std::string, std::string>> loopTargets;

    std::vector<Instruction> code;
    int temp = 0;
    int label = 0;

    std::string newTemp() {
        return "%t" + std::to_string(temp++);
    }

    std::string newLabel() {
        return "L" + std::to_string(label++);
    }

    void markLabel(const std::string& name) {
        Instruction i{};
        i.op = Op::Label;
        i.name = name;
        code.push_back(i);
    }

    void jump(const std::string& name) {
        Instruction i{};
        i.op = Op::Jump;
        i.name = name;
        code.push_back(i);
    }

    static bool isComparison(const std::string& op) {
        return op == "==" || op == "!=" ||
               op == "<" || op == ">" ||
               op == "<=" || op == ">=";
    }

    std::string expression(const ExprPtr& e) {
        if (auto l = std::dynamic_pointer_cast<Literal>(e)) {
            std::string id = newTemp();

            Instruction i{};
            i.result = id;
            i.value = l->value;

            if (l->isString) {
                i.op = Op::ConstString;
                i.value = decodeString(l->value);
            } else {
                i.op = Op::ConstNumber;
            }

            code.push_back(i);
            return id;
        }

        if (auto v = std::dynamic_pointer_cast<Variable>(e)) {
            std::string id = newTemp();

            Instruction i{};
            i.op = Op::Load;
            i.result = id;
            i.name = v->name;

            code.push_back(i);
            return id;
        }

        if (auto u = std::dynamic_pointer_cast<Unary>(e)) {
            if (u->op != "-")
                throw std::runtime_error(
                    "Logical NOT is only supported in conditions"
                );

            std::string operand = expression(u->operand);
            std::string id = newTemp();

            Instruction i{};
            i.op = Op::Neg;
            i.result = id;
            i.a = operand;

            code.push_back(i);
            return id;
        }

        if (auto b = std::dynamic_pointer_cast<Binary>(e)) {
            if (b->op == "&&" || b->op == "||" ||
                isComparison(b->op)) {
                throw std::runtime_error(
                    "Logical and comparison expressions are only supported in conditions"
                );
            }

            std::string left = expression(b->left);
            std::string right = expression(b->right);
            std::string id = newTemp();

            Instruction i{};
            i.result = id;
            i.a = left;
            i.b = right;

            if (b->op == "+") i.op = Op::Add;
            else if (b->op == "-") i.op = Op::Sub;
            else if (b->op == "*") i.op = Op::Mul;
            else if (b->op == "/") i.op = Op::Div;
            else throw std::runtime_error(
                "Unknown binary operator: " + b->op
            );

            code.push_back(i);
            return id;
        }

        throw std::runtime_error("Unknown AST expression");
    }

    static std::string decodeString(const std::string& raw) {
        std::string result;

        for (size_t i = 1; i + 1 < raw.size(); ++i) {
            char c = raw[i];

            if (c == '\\' && i + 1 < raw.size() - 1) {
                char next = raw[++i];

                switch (next) {
                    case 'n': result += '\n'; break;
                    case 'r': result += '\r'; break;
                    case 't': result += '\t'; break;
                    case '\\': result += '\\'; break;
                    case '"': result += '"'; break;
                    case '\'': result += '\''; break;
                    default: result += next; break;
                }
            } else {
                result += c;
            }
        }

        return result;
    }

    // Generates control flow, not a numeric boolean value.
    // Every path ends at either trueLabel or falseLabel.
    void emitCondition(
        const ExprPtr& e,
        const std::string& trueLabel,
        const std::string& falseLabel
    ) {
        if (auto u = std::dynamic_pointer_cast<Unary>(e)) {
            if (u->op != "!")
                throw std::runtime_error(
                    "Unsupported unary condition: " + u->op
                );

            emitCondition(u->operand, falseLabel, trueLabel);
            return;
        }

        if (auto b = std::dynamic_pointer_cast<Binary>(e)) {
            if (b->op == "&&") {
                std::string next = newLabel();

                emitCondition(b->left, next, falseLabel);
                markLabel(next);
                emitCondition(b->right, trueLabel, falseLabel);
                return;
            }

            if (b->op == "||") {
                std::string next = newLabel();

                emitCondition(b->left, trueLabel, next);
                markLabel(next);
                emitCondition(b->right, trueLabel, falseLabel);
                return;
            }

            if (isComparison(b->op)) {
                std::string left = expression(b->left);
                std::string right = expression(b->right);

                Instruction test{};
                test.op = Op::BranchCompare;
                test.result = "true";
                test.a = left;
                test.b = right;
                test.value = b->op;
                test.name = trueLabel;
                code.push_back(test);

                jump(falseLabel);
                return;
            }
        }

        throw std::runtime_error(
            "Condition must contain comparisons, &&, || or !"
        );
    }


    void statements(const std::vector<StmtPtr>& body) {
        for (const auto& s : body) {
            if (auto d = std::dynamic_pointer_cast<Declaration>(s)) {
                std::string value = expression(d->value);

                Instruction i{};
                i.op = Op::Store;
                i.name = d->name;
                i.a = value;
                code.push_back(i);
            }
            else if (auto a =
                std::dynamic_pointer_cast<Assignment>(s)) {
                std::string value = expression(a->value);

                Instruction i{};
                i.op = Op::Store;
                i.name = a->name;
                i.a = value;
                code.push_back(i);
            }
            else if (auto l = std::dynamic_pointer_cast<Log>(s)) {
                Instruction i{};
                i.op = Op::Print;
                i.a = expression(l->value);
                code.push_back(i);
            }
            else if (auto branch =
                std::dynamic_pointer_cast<IfStatement>(s)) {

                std::string thenLabel = newLabel();
                std::string elseLabel = newLabel();
                std::string endLabel = newLabel();

                emitCondition(
                    branch->condition,
                    thenLabel,
                    elseLabel
                );

                markLabel(thenLabel);
                statements(branch->thenBody);

                if (!branch->elseBody.empty())
                    jump(endLabel);

                markLabel(elseLabel);
                statements(branch->elseBody);

                if (!branch->elseBody.empty())
                    markLabel(endLabel);
            }
            else if (std::dynamic_pointer_cast<BreakStatement>(s)) {
                if (loopTargets.empty())
                    throw std::runtime_error("'break' used outside a loop");

                jump(loopTargets.back().second);
            }
            else if (std::dynamic_pointer_cast<ContinueStatement>(s)) {
                if (loopTargets.empty())
                    throw std::runtime_error("'continue' used outside a loop");

                jump(loopTargets.back().first);
            }
            else if (auto loop =
                std::dynamic_pointer_cast<WhileStatement>(s)) {

                std::string startLabel = newLabel();
                std::string bodyLabel = newLabel();
                std::string endLabel = newLabel();

                markLabel(startLabel);

                emitCondition(
                    loop->condition,
                    bodyLabel,
                    endLabel
                );

                markLabel(bodyLabel);

                loopTargets.push_back({startLabel, endLabel});
                statements(loop->body);
                loopTargets.pop_back();

                jump(startLabel);
                markLabel(endLabel);
            }
            else if (auto loop =
                std::dynamic_pointer_cast<ForStatement>(s)) {

                if (loop->initializer)
                    statements({loop->initializer});

                std::string startLabel = newLabel();
                std::string bodyLabel = newLabel();
                std::string updateLabel = newLabel();
                std::string endLabel = newLabel();

                markLabel(startLabel);

                if (loop->condition) {
                    emitCondition(
                        loop->condition,
                        bodyLabel,
                        endLabel
                    );
                } else {
                    jump(bodyLabel);
                }

                markLabel(bodyLabel);

                loopTargets.push_back({updateLabel, endLabel});
                statements(loop->body);
                loopTargets.pop_back();

                markLabel(updateLabel);

                if (loop->update)
                    statements({loop->update});

                jump(startLabel);
                markLabel(endLabel);
            }
        }
    }

public:
    std::vector<Instruction> generate(
        const std::vector<StmtPtr>& input
    ) {
        statements(input);
        return code;
    }
};

}
