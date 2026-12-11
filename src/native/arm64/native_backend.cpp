#include <cstdlib>
#include <cerrno>
#include "native_backend.hpp"
#include "encoder.hpp"
#include "../../elf/elf_writer.hpp"

#include <unordered_map>
#include <variant>
#include <vector>
#include <string>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <cstdint>

namespace merajs::arm64 {

using Value = std::variant<std::string, size_t>;

struct StringFixup {
    size_t instruction;
    size_t dataOffset;
};

struct BranchFixup {
    size_t instruction;
    std::string label;
    bool conditional;
};

bool NativeBackend::compile(
    const std::vector<Instruction>& code,
    const std::string& output,
    std::string& error
) {
    try {
        Encoder encoder;

        std::unordered_map<std::string, size_t> tempSlots;
        std::unordered_map<std::string, size_t> variableSlots;
        std::unordered_map<std::string, Value> temps;
        std::unordered_map<std::string, Value> variables;

        size_t slotCount = 0;

        // Reserve stack slots for every temporary and variable.
        for (const auto& i : code) {
            if (!i.result.empty() &&
                !tempSlots.count(i.result)) {
                tempSlots[i.result] = slotCount++;
            }

            if (i.op == Op::Store &&
                !variableSlots.count(i.name)) {
                variableSlots[i.name] = slotCount++;
            }
        }

        // 4080 bytes, aligned to 16.
        // Last 128 bytes are reserved for numeric output.
        constexpr uint16_t FRAME_SIZE = 4080;
        constexpr uint16_t BUFFER_SIZE = 128;
        constexpr uint16_t BUFFER_BASE =
            FRAME_SIZE - BUFFER_SIZE;

        if (slotCount * 8 > BUFFER_BASE)
            throw std::runtime_error(
                "Stack slot limit exceeded"
            );

        encoder.subImm(31, 31, FRAME_SIZE);

        std::vector<uint8_t> data;
        std::vector<StringFixup> fixups;

        std::unordered_map<std::string, size_t> labels;
        std::vector<BranchFixup> branchFixups;

        auto slotOffset = [&](size_t slot) -> uint16_t {
            size_t offset = slot * 8;

            if (offset + 8 > BUFFER_BASE)
                throw std::runtime_error("Invalid stack slot");

            return static_cast<uint16_t>(offset);
        };

        auto get = [&](const std::string& id) -> Value {
            auto it = temps.find(id);

            if (it == temps.end())
                throw std::runtime_error(
                    "Unknown temporary: " + id
                );

            return it->second;
        };

        auto loadValue = [&](const Value& value, uint8_t reg) {
            if (!std::holds_alternative<size_t>(value))
                throw std::runtime_error(
                    "Expected numeric value"
                );

            encoder.ldr(
                reg,
                31,
                slotOffset(std::get<size_t>(value))
            );
        };

        auto storeTemp = [&](const std::string& id, uint8_t reg) {
            auto it = tempSlots.find(id);

            if (it == tempSlots.end())
                throw std::runtime_error(
                    "Missing temporary slot: " + id
                );

            encoder.str(reg, 31, slotOffset(it->second));
            temps[id] = it->second;
        };

        auto printNumber = [&](const Value& value) {
            loadValue(value, 9);

            // x10 = 10
            encoder.movImmediate(10, 10);

            // x11 = address of the end of the stack buffer.
            encoder.addImm(11, 31, BUFFER_BASE + BUFFER_SIZE - 1);

            // x15 = sign flag.
            encoder.movImmediate(15, 0);

            // Signed comparison with zero.
            encoder.cmpZero(9);

            // B.GE nonnegative
            size_t positiveBranch = encoder.bCond(10);

            // Negative: remember sign and negate.
            encoder.movImmediate(15, 1);
            encoder.sub(9, 31, 9);

            size_t positiveTarget = encoder.code().size();
            encoder.patchBCond(positiveBranch, positiveTarget);

            // Convert digits in reverse order.
            size_t loopStart = encoder.code().size();

            // x12 = unsigned quotient (x9 / 10)
            encoder.udiv(12, 9, 10);

            // x13 = remainder (x9 - x12 * 10)
            encoder.msub(13, 12, 10, 9);

            // ASCII digit.
            encoder.addImm(13, 13, 48);

            // Store byte and move buffer pointer backwards.
            encoder.strb(13, 11);
            encoder.subImm(11, 11, 1);

            // Continue with quotient.
            encoder.movReg(9, 12);
            encoder.cmpZero(9);

            // B.NE loopStart
            size_t loopBranch = encoder.bCond(1);
            encoder.patchBCond(loopBranch, loopStart);

            // If negative, append '-'.
            encoder.cmpZero(15);
            size_t noSignBranch = encoder.bCond(0);

            encoder.movImmediate(13, 45);
            encoder.strb(13, 11);
            encoder.subImm(11, 11, 1);

            size_t noSignTarget = encoder.code().size();
            encoder.patchBCond(noSignBranch, noSignTarget);

            // x1 = first character.
            encoder.addImm(1, 11, 1);

            // x2 = length.
            // endAddress - currentPointer - 1
            encoder.addImm(2, 31, BUFFER_BASE + BUFFER_SIZE - 1);
            encoder.sub(2, 2, 11);

            // Linux AArch64 write(1, x1, x2)
            encoder.movImmediate(0, 1);
            encoder.movImmediate(8, 64);
            encoder.svc();

            // Write newline after the number.
            encoder.addImm(1, 31, BUFFER_BASE);
            encoder.movImmediate(13, 10);
            encoder.strb(13, 1);
            encoder.movImmediate(2, 1);
            encoder.movImmediate(0, 1);
            encoder.movImmediate(8, 64);
            encoder.svc();
        };

        auto emitRuntimeError = [&](const std::string& message) {
            // write(2, message, length)
            encoder.movImmediate(0, 2);

            size_t adrIndex = encoder.code().size();
            encoder.adr(1, 0);

            encoder.movImmediate(2, message.size());
            encoder.movImmediate(8, 64);
            encoder.svc();

            fixups.push_back({adrIndex, data.size()});
            data.insert(data.end(), message.begin(), message.end());

            // exit(1)
            encoder.movImmediate(0, 1);
            encoder.movImmediate(8, 93);
            encoder.svc();
        };

        for (const auto& i : code) {
            switch (i.op) {
                case Op::ConstNumber: {
                    errno = 0;
                    char* end = nullptr;

                    long long parsed = std::strtoll(
                        i.value.c_str(),
                        &end,
                        10
                    );

                    if (errno == ERANGE ||
                        end == i.value.c_str() ||
                        *end != '\0') {
                        throw std::runtime_error(
                            "Invalid signed 64-bit integer constant: [" +
                            i.value + "]"
                        );
                    }

                    int64_t integer = static_cast<int64_t>(parsed);

                    encoder.movImmediate(
                        9,
                        static_cast<uint64_t>(integer)
                    );

                    storeTemp(i.result, 9);
                    break;
                }

                case Op::ConstString: {
                    temps[i.result] = i.value;
                    break;
                }

                case Op::Store: {
                    Value value = get(i.a);

                    if (std::holds_alternative<std::string>(value)) {
                        variables[i.name] = value;
                    } else {
                        loadValue(value, 9);

                        size_t slot = variableSlots.at(i.name);
                        encoder.str(9, 31, slotOffset(slot));

                        variables[i.name] = slot;
                    }

                    break;
                }

                case Op::Load: {
                    auto it = variables.find(i.name);

                    if (it == variables.end())
                        throw std::runtime_error(
                            "Undefined variable: " + i.name
                        );

                    if (std::holds_alternative<std::string>(it->second)) {
                        temps[i.result] = it->second;
                    } else {
                        loadValue(it->second, 9);
                        storeTemp(i.result, 9);
                    }

                    break;
                }

                case Op::Neg: {
                    Value value = get(i.a);
                    loadValue(value, 9);
                    encoder.sub(11, 31, 9);
                    storeTemp(i.result, 11);
                    break;
                }

                case Op::Add: {
                    Value a = get(i.a);
                    Value b = get(i.b);

                    if (std::holds_alternative<std::string>(a) ||
                        std::holds_alternative<std::string>(b)) {
                        if (!std::holds_alternative<std::string>(a) ||
                            !std::holds_alternative<std::string>(b)) {
                            throw std::runtime_error(
                                "String concatenation with numbers is not supported"
                            );
                        }

                        temps[i.result] =
                            std::get<std::string>(a) +
                            std::get<std::string>(b);
                        break;
                    }

                    loadValue(a, 9);
                    loadValue(b, 10);
                    encoder.adds(11, 9, 10);

                    // B.VC skips the error handler if no overflow occurred.
                    size_t noOverflow = encoder.bCond(7);

                    emitRuntimeError(
                        "Runtime error: integer overflow\n"
                    );

                    encoder.patchBCond(
                        noOverflow,
                        encoder.code().size()
                    );

                    storeTemp(i.result, 11);
                    break;
                }

                case Op::Sub:
                case Op::Mul:
                case Op::Div: {
                    Value a = get(i.a);
                    Value b = get(i.b);

                    loadValue(a, 9);
                    loadValue(b, 10);

                    if (i.op == Op::Sub) {
                        encoder.subs(11, 9, 10);

                        // B.VC skips the error handler if no overflow occurred.
                        size_t noOverflow = encoder.bCond(7);

                        emitRuntimeError(
                            "Runtime error: integer overflow\n"
                        );

                        encoder.patchBCond(
                            noOverflow,
                            encoder.code().size()
                        );
                    }
                    else if (i.op == Op::Mul) {
                        // Full signed product: high 64 bits and low 64 bits.
                        encoder.smulh(12, 9, 10);
                        encoder.mul(11, 9, 10);

                        // If low result is nonnegative, high must be zero.
                        encoder.cmpZero(11);
                        size_t negativeBranch = encoder.bCond(4); // B.MI

                        encoder.cmpZero(12);
                        size_t positiveOK = encoder.bCond(0); // B.EQ

                        emitRuntimeError(
                            "Runtime error: integer overflow\n"
                        );

                        // Negative results continue to the -1 check.
                        encoder.patchBCond(
                            negativeBranch,
                            encoder.code().size()
                        );

                        encoder.movImmediate(13, UINT64_MAX);
                        encoder.cmp(12, 13);
                        size_t negativeOK = encoder.bCond(0); // B.EQ

                        emitRuntimeError(
                            "Runtime error: integer overflow\n"
                        );

                        // Both valid cases jump to the end.
                        size_t successTarget = encoder.code().size();

                        encoder.patchBCond(positiveOK, successTarget);
                        encoder.patchBCond(negativeOK, successTarget);
                    }
                    else {
                        // AArch64 SDIV silently returns zero for divisor zero.
                        encoder.cmpZero(10);

                        size_t nonZeroBranch = encoder.bCond(1);

                        emitRuntimeError(
                            "Runtime error: division by zero\n"
                        );

                        encoder.patchBCond(
                            nonZeroBranch,
                            encoder.code().size()
                        );

                        encoder.sdiv(11, 9, 10);
                    }

                    storeTemp(i.result, 11);
                    break;
                }

                case Op::BranchCompare: {
                    Value a = get(i.a);
                    Value b = get(i.b);

                    loadValue(a, 9);
                    loadValue(b, 10);
                    encoder.cmp(9, 10);

                    // ARM64 condition codes for signed comparisons.
                    uint8_t trueCondition;

                    if (i.value == "==") trueCondition = 0;       // EQ
                    else if (i.value == "!=") trueCondition = 1;  // NE
                    else if (i.value == "<") trueCondition = 11;  // LT
                    else if (i.value == ">") trueCondition = 12;  // GT
                    else if (i.value == "<=") trueCondition = 13; // LE
                    else if (i.value == ">=") trueCondition = 10; // GE
                    else
                        throw std::runtime_error(
                            "Unsupported comparison operator: " + i.value
                        );

                    // BranchCompare normally branches when false.
                    // result == "true" requests the opposite behavior.
                    uint8_t condition = i.result == "true"
                        ? trueCondition
                        : static_cast<uint8_t>(trueCondition ^ 1u);

                    size_t branch = encoder.bCond(condition);
                    branchFixups.push_back({
                        branch,
                        i.name,
                        true
                    });
                    break;
                }

                case Op::Jump: {
                    size_t branch = encoder.b();
                    branchFixups.push_back({
                        branch,
                        i.name,
                        false
                    });
                    break;
                }

                case Op::Label: {
                    if (!labels.emplace(
                            i.name,
                            encoder.code().size()
                        ).second) {
                        throw std::runtime_error(
                            "Duplicate label: " + i.name
                        );
                    }
                    break;
                }

                case Op::Print: {
                    Value value = get(i.a);

                    if (std::holds_alternative<std::string>(value)) {
                        const std::string& message =
                            std::get<std::string>(value);

                        if (message.size() > 65534)
                            throw std::runtime_error(
                                "Output string is too long"
                            );

                        encoder.movImmediate(0, 1);

                        size_t adrIndex = encoder.code().size();
                        encoder.adr(1, 0);

                        encoder.movImmediate(2, message.size() + 1);
                        encoder.movImmediate(8, 64);
                        encoder.svc();

                        fixups.push_back({
                            adrIndex,
                            data.size()
                        });

                        data.insert(
                            data.end(),
                            message.begin(),
                            message.end()
                        );

                        data.push_back('\n');
                    } else {
                        printNumber(value);
                    }

                    break;
                }
            }
        }

        // Linux exit(0)
        encoder.movImmediate(0, 0);
        encoder.movImmediate(8, 93);
        encoder.svc();

        // Patch conditional and unconditional branches.
        for (const auto& fixup : branchFixups) {
            auto target = labels.find(fixup.label);

            if (target == labels.end()) {
                throw std::runtime_error(
                    "Unknown label: " + fixup.label
                );
            }

            if (fixup.conditional)
                encoder.patchBCond(fixup.instruction, target->second);
            else
                encoder.patchB(fixup.instruction, target->second);
        }

        // Patch string addresses.
        size_t codeSize = encoder.code().size() * 4;

        for (const auto& fixup : fixups) {
            int64_t target =
                static_cast<int64_t>(codeSize + fixup.dataOffset);

            int64_t source =
                static_cast<int64_t>(fixup.instruction * 4);

            int64_t relative = target - source;

            encoder.patchAdr(
                fixup.instruction,
                static_cast<int32_t>(relative)
            );
        }

        auto payload = encoder.bytes();
        payload.insert(payload.end(), data.begin(), data.end());

        if (!ElfWriter::writeAArch64(output, payload, 0))
            throw std::runtime_error("Cannot write ELF file");

        return true;

    } catch (const std::exception& e) {
        error = e.what();
        return false;
    }
}

}
