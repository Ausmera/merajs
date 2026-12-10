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
    std::vector<Instruction> code;
    int temp = 0;
    int label = 0;

    std::string newTemp() {
        return "%t" + std::to_string(temp++);
    }

    std::string newLabel() {
        return "L" + std::to_string(label++);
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
                throw std::runtime_error("Unknown unary operator");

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
                "Comparison is only supported in if conditions"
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

                auto condition =
                    std::dynamic_pointer_cast<Binary>(
                        branch->condition
                    );

                if (!condition ||
                    (condition->op != "==" &&
                     condition->op != "!=" &&
                     condition->op != "<" &&
                     condition->op != ">" &&
                     condition->op != "<=" &&
                     condition->op != ">=")) {
                    throw std::runtime_error(
                        "if requires a comparison expression"
                    );
                }

                std::string left = expression(condition->left);
                std::string right = expression(condition->right);

                std::string elseLabel = newLabel();
                std::string endLabel = newLabel();

                Instruction test{};
                test.op = Op::BranchCompare;
                test.a = left;
                test.b = right;
                test.value = condition->op;
                test.name = elseLabel;
                code.push_back(test);

                statements(branch->thenBody);

                if (!branch->elseBody.empty()) {
                    Instruction jump{};
                    jump.op = Op::Jump;
                    jump.name = endLabel;
                    code.push_back(jump);
                }

                Instruction elseMark{};
                elseMark.op = Op::Label;
                elseMark.name = elseLabel;
                code.push_back(elseMark);

                statements(branch->elseBody);

                if (!branch->elseBody.empty()) {
                    Instruction endMark{};
                    endMark.op = Op::Label;
                    endMark.name = endLabel;
                    code.push_back(endMark);
                }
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
