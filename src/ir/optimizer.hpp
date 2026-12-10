#pragma once
#include "ir.hpp"
#include <unordered_map>
#include <cmath>
#include <string>
#include <vector>

namespace merajs {
class IROptimizer {
public:
    std::vector<Instruction> optimize(
        const std::vector<Instruction>& input
    ) {
        std::vector<Instruction> code = input;

        // Таблица известных числовых констант.
        std::unordered_map<std::string, double> constants;

        for (auto& i : code) {
            if (i.op == Op::ConstNumber) {
                try {
                    constants[i.result] = std::stod(i.value);
                } catch (...) {
                    constants.erase(i.result);
                }
                continue;
            }

            if (i.op == Op::ConstString || i.op == Op::Load) {
                constants.erase(i.result);
                continue;
            }

            if (i.op == Op::Neg) {
                auto operand = constants.find(i.a);

                if (operand != constants.end()) {
                    double result = -operand->second;

                    if (std::isfinite(result)) {
                        i.op = Op::ConstNumber;
                        i.value = std::to_string(result);
                        i.a.clear();
                        constants[i.result] = result;
                        continue;
                    }
                }

                constants.erase(i.result);
                continue;
            }

            if (i.op == Op::Add || i.op == Op::Sub ||
                i.op == Op::Mul || i.op == Op::Div) {

                auto left = constants.find(i.a);
                auto right = constants.find(i.b);

                if (left != constants.end() &&
                    right != constants.end()) {

                    double a = left->second;
                    double b = right->second;
                    double result = 0;
                    bool valid = true;

                    switch (i.op) {
                        case Op::Add: result = a + b; break;
                        case Op::Sub: result = a - b; break;
                        case Op::Mul: result = a * b; break;
                        case Op::Div:
                            if (b == 0) valid = false;
                            else result = a / b;
                            break;
                        default: valid = false; break;
                    }

                    if (valid && std::isfinite(result)) {
                        i.op = Op::ConstNumber;
                        i.value = std::to_string(result);
                        i.a.clear();
                        i.b.clear();

                        constants[i.result] = result;
                        continue;
                    }
                }

                constants.erase(i.result);
            }
        }

        // Удаляем константы, на которые больше никто не ссылается.
        std::unordered_map<std::string, int> uses;

        for (const auto& i : code) {
            if (i.op == Op::Store || i.op == Op::Print)
                uses[i.a]++;

            if (i.op == Op::Neg)
                uses[i.a]++;

            if (i.op == Op::Add || i.op == Op::Sub ||
                i.op == Op::Mul || i.op == Op::Div) {
                uses[i.a]++;
                uses[i.b]++;
            }
        }

        std::vector<Instruction> optimized;

        for (const auto& i : code) {
            if ((i.op == Op::ConstNumber ||
                 i.op == Op::ConstString) &&
                uses[i.result] == 0) {
                continue;
            }

            optimized.push_back(i);
        }

        return optimized;
    }
};
}
