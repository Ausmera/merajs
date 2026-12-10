#pragma once

#include "ir.hpp"

#include <cerrno>
#include <cstdlib>
#include <cstdint>
#include <limits>
#include <string>
#include <unordered_map>
#include <vector>

namespace merajs {

class IROptimizer {
    static bool parseInteger(const std::string& text, int64_t& value) {
        errno = 0;
        char* end = nullptr;

        long long parsed = std::strtoll(text.c_str(), &end, 10);

        if (errno == ERANGE ||
            end == text.c_str() ||
            *end != '\0') {
            return false;
        }

        value = static_cast<int64_t>(parsed);
        return true;
    }

public:
    std::vector<Instruction> optimize(
        const std::vector<Instruction>& input
    ) {
        std::vector<Instruction> code = input;

        std::unordered_map<std::string, int64_t> constants;

        for (auto& i : code) {
            if (i.op == Op::ConstNumber) {
                int64_t value;

                if (parseInteger(i.value, value))
                    constants[i.result] = value;
                else
                    constants.erase(i.result);

                continue;
            }

            if (i.op == Op::ConstString || i.op == Op::Load) {
                constants.erase(i.result);
                continue;
            }

            if (i.op == Op::Neg) {
                auto operand = constants.find(i.a);

                if (operand != constants.end()) {
                    int64_t result;

                    if (!__builtin_sub_overflow(
                            int64_t{0},
                            operand->second,
                            &result
                        )) {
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

                    int64_t a = left->second;
                    int64_t b = right->second;
                    int64_t result = 0;
                    bool valid = true;

                    switch (i.op) {
                        case Op::Add:
                            valid = !__builtin_add_overflow(
                                a, b, &result
                            );
                            break;

                        case Op::Sub:
                            valid = !__builtin_sub_overflow(
                                a, b, &result
                            );
                            break;

                        case Op::Mul:
                            valid = !__builtin_mul_overflow(
                                a, b, &result
                            );
                            break;

                        case Op::Div:
                            if (b == 0 ||
                                (a == std::numeric_limits<int64_t>::min() &&
                                 b == -1)) {
                                valid = false;
                            } else {
                                result = a / b;
                            }
                            break;

                        default:
                            valid = false;
                            break;
                    }

                    if (valid) {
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

        // Remove unused constants.
        std::unordered_map<std::string, int> uses;

        for (const auto& i : code) {
            if (i.op == Op::Store || i.op == Op::Print)
                uses[i.a]++;

            if (i.op == Op::Neg)
                uses[i.a]++;

            if (i.op == Op::Add || i.op == Op::Sub ||
                i.op == Op::Mul || i.op == Op::Div ||
                i.op == Op::BranchCompare) {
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
