#include "encoder.hpp"
#include <stdexcept>

namespace merajs::arm64 {

void Encoder::movz(uint8_t rd, uint16_t imm, uint8_t shift) {
    if (rd > 30 || shift > 48 || shift % 16)
        throw std::runtime_error("Invalid MOVZ operands");

    instructions.push_back(
        0xD2800000u |
        (static_cast<uint32_t>(shift / 16) << 21) |
        (static_cast<uint32_t>(imm) << 5) | rd
    );
}

void Encoder::movk(uint8_t rd, uint16_t imm, uint8_t shift) {
    if (rd > 30 || shift > 48 || shift % 16)
        throw std::runtime_error("Invalid MOVK operands");

    instructions.push_back(
        0xF2800000u |
        (static_cast<uint32_t>(shift / 16) << 21) |
        (static_cast<uint32_t>(imm) << 5) | rd
    );
}

void Encoder::movImmediate(uint8_t rd, uint64_t value) {
    bool first = true;

    for (uint8_t shift = 0; shift <= 48; shift += 16) {
        uint16_t part = (value >> shift) & 0xFFFF;

        if (part != 0 || first) {
            if (first) {
                movz(rd, part, shift);
                first = false;
            } else {
                movk(rd, part, shift);
            }
        }
    }
}

void Encoder::movReg(uint8_t rd, uint8_t rn) {
    instructions.push_back(
        0xAA0003E0u |
        (static_cast<uint32_t>(rn) << 16) | rd
    );
}

void Encoder::add(uint8_t rd, uint8_t rn, uint8_t rm) {
    instructions.push_back(
        0x8B000000u |
        (static_cast<uint32_t>(rm) << 16) |
        (static_cast<uint32_t>(rn) << 5) | rd
    );
}

void Encoder::sub(uint8_t rd, uint8_t rn, uint8_t rm) {
    instructions.push_back(
        0xCB000000u |
        (static_cast<uint32_t>(rm) << 16) |
        (static_cast<uint32_t>(rn) << 5) | rd
    );
}

void Encoder::adds(uint8_t rd, uint8_t rn, uint8_t rm) {
    instructions.push_back(
        0xAB000000u |
        (static_cast<uint32_t>(rm) << 16) |
        (static_cast<uint32_t>(rn) << 5) | rd
    );
}

void Encoder::subs(uint8_t rd, uint8_t rn, uint8_t rm) {
    instructions.push_back(
        0xEB000000u |
        (static_cast<uint32_t>(rm) << 16) |
        (static_cast<uint32_t>(rn) << 5) | rd
    );
}

void Encoder::mul(uint8_t rd, uint8_t rn, uint8_t rm) {
    instructions.push_back(
        0x9B007C00u |
        (static_cast<uint32_t>(rm) << 16) |
        (static_cast<uint32_t>(rn) << 5) | rd
    );
}

void Encoder::smulh(uint8_t rd, uint8_t rn, uint8_t rm) {
    instructions.push_back(
        0x9B407C00u |
        (static_cast<uint32_t>(rm) << 16) |
        (static_cast<uint32_t>(rn) << 5) | rd
    );
}

void Encoder::sdiv(uint8_t rd, uint8_t rn, uint8_t rm) {
    instructions.push_back(
        0x9AC00C00u |
        (static_cast<uint32_t>(rm) << 16) |
        (static_cast<uint32_t>(rn) << 5) | rd
    );
}

void Encoder::udiv(uint8_t rd, uint8_t rn, uint8_t rm) {
    instructions.push_back(
        0x9AC00800u |
        (static_cast<uint32_t>(rm) << 16) |
        (static_cast<uint32_t>(rn) << 5) | rd
    );
}

void Encoder::msub(uint8_t rd, uint8_t rn, uint8_t rm, uint8_t ra) {
    instructions.push_back(
        0x9B008000u |
        (static_cast<uint32_t>(rm) << 16) |
        (static_cast<uint32_t>(ra) << 10) |
        (static_cast<uint32_t>(rn) << 5) | rd
    );
}

void Encoder::addImm(uint8_t rd, uint8_t rn, uint16_t imm) {
    if (imm > 4095)
        throw std::runtime_error("ADD immediate too large");

    instructions.push_back(
        0x91000000u |
        (static_cast<uint32_t>(imm) << 10) |
        (static_cast<uint32_t>(rn) << 5) | rd
    );
}

void Encoder::subImm(uint8_t rd, uint8_t rn, uint16_t imm) {
    if (imm > 4095)
        throw std::runtime_error("SUB immediate too large");

    instructions.push_back(
        0xD1000000u |
        (static_cast<uint32_t>(imm) << 10) |
        (static_cast<uint32_t>(rn) << 5) | rd
    );
}

void Encoder::ldr(uint8_t rt, uint8_t rn, uint16_t offset) {
    if (offset % 8 || offset / 8 > 4095)
        throw std::runtime_error("Invalid LDR offset");

    instructions.push_back(
        0xF9400000u |
        (static_cast<uint32_t>(offset / 8) << 10) |
        (static_cast<uint32_t>(rn) << 5) | rt
    );
}

void Encoder::str(uint8_t rt, uint8_t rn, uint16_t offset) {
    if (offset % 8 || offset / 8 > 4095)
        throw std::runtime_error("Invalid STR offset");

    instructions.push_back(
        0xF9000000u |
        (static_cast<uint32_t>(offset / 8) << 10) |
        (static_cast<uint32_t>(rn) << 5) | rt
    );
}

void Encoder::strb(uint8_t rt, uint8_t rn) {
    instructions.push_back(
        0x39000000u |
        (static_cast<uint32_t>(rn) << 5) | rt
    );
}

void Encoder::cmp(uint8_t rn, uint8_t rm) {
    instructions.push_back(
        0xEB00001Fu |
        (static_cast<uint32_t>(rm) << 16) |
        (static_cast<uint32_t>(rn) << 5)
    );
}

void Encoder::cmpZero(uint8_t rn) {
    instructions.push_back(
        0xF100001Fu |
        (static_cast<uint32_t>(rn) << 5)
    );
}

size_t Encoder::bCond(uint8_t condition) {
    if (condition > 15)
        throw std::runtime_error("Invalid branch condition");

    size_t index = instructions.size();
    instructions.push_back(0x54000000u | condition);
    return index;
}

size_t Encoder::b() {
    size_t index = instructions.size();
    instructions.push_back(0x14000000u);
    return index;
}

void Encoder::patchB(size_t index, size_t target) {
    if (index >= instructions.size())
        throw std::runtime_error("Invalid branch index");

    int64_t delta =
        static_cast<int64_t>(target) -
        static_cast<int64_t>(index);

    if (delta < -(1LL << 25) || delta >= (1LL << 25))
        throw std::runtime_error("Branch target out of range");

    instructions[index] =
        0x14000000u |
        (static_cast<uint32_t>(delta) & 0x03FFFFFFu);
}

void Encoder::patchBCond(size_t index, size_t target) {
    if (index >= instructions.size())
        throw std::runtime_error("Invalid branch index");

    int64_t delta =
        static_cast<int64_t>(target) -
        static_cast<int64_t>(index);

    if (delta < -(1 << 18) || delta >= (1 << 18))
        throw std::runtime_error("Branch target out of range");

    instructions[index] =
        0x54000000u |
        ((static_cast<uint32_t>(delta) & 0x7FFFFu) << 5) |
        (instructions[index] & 15u);
}

void Encoder::adr(uint8_t rd, int32_t offset) {
    if (rd > 30 || offset < -1048576 || offset > 1048575)
        throw std::runtime_error("Invalid ADR operands");

    uint32_t imm = static_cast<uint32_t>(offset) & 0x1FFFFF;

    instructions.push_back(
        0x10000000u |
        ((imm & 3u) << 29) |
        (((imm >> 2) & 0x7FFFFu) << 5) | rd
    );
}

void Encoder::patchAdr(size_t index, int32_t offset) {
    if (index >= instructions.size() ||
        offset < -1048576 || offset > 1048575)
        throw std::runtime_error("Invalid ADR patch");

    uint32_t imm = static_cast<uint32_t>(offset) & 0x1FFFFF;

    instructions[index] =
        0x10000000u |
        ((imm & 3u) << 29) |
        (((imm >> 2) & 0x7FFFFu) << 5) |
        (instructions[index] & 31u);
}

void Encoder::svc(uint16_t imm) {
    instructions.push_back(
        0xD4000001u |
        (static_cast<uint32_t>(imm) << 5)
    );
}

const std::vector<uint32_t>& Encoder::code() const {
    return instructions;
}

std::vector<uint8_t> Encoder::bytes() const {
    std::vector<uint8_t> result;

    for (uint32_t instruction : instructions) {
        result.push_back(instruction & 0xFF);
        result.push_back((instruction >> 8) & 0xFF);
        result.push_back((instruction >> 16) & 0xFF);
        result.push_back((instruction >> 24) & 0xFF);
    }

    return result;
}

}
