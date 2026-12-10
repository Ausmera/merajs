#pragma once
#include <cstdint>
#include <cstddef>
#include <vector>

namespace merajs::arm64 {

class Encoder {
    std::vector<uint32_t> instructions;

public:
    void movz(uint8_t rd, uint16_t imm, uint8_t shift = 0);
    void movk(uint8_t rd, uint16_t imm, uint8_t shift = 0);
    void movImmediate(uint8_t rd, uint64_t value);
    void movReg(uint8_t rd, uint8_t rn);

    void add(uint8_t rd, uint8_t rn, uint8_t rm);
    void sub(uint8_t rd, uint8_t rn, uint8_t rm);
    void adds(uint8_t rd, uint8_t rn, uint8_t rm);
    void subs(uint8_t rd, uint8_t rn, uint8_t rm);
    void mul(uint8_t rd, uint8_t rn, uint8_t rm);
    void smulh(uint8_t rd, uint8_t rn, uint8_t rm);
    void sdiv(uint8_t rd, uint8_t rn, uint8_t rm);
    void udiv(uint8_t rd, uint8_t rn, uint8_t rm);
    void msub(uint8_t rd, uint8_t rn, uint8_t rm, uint8_t ra);

    void addImm(uint8_t rd, uint8_t rn, uint16_t imm);
    void subImm(uint8_t rd, uint8_t rn, uint16_t imm);

    void ldr(uint8_t rt, uint8_t rn, uint16_t offset);
    void str(uint8_t rt, uint8_t rn, uint16_t offset);
    void strb(uint8_t rt, uint8_t rn);

    void cmp(uint8_t rn, uint8_t rm);
    void cmpZero(uint8_t rn);

    size_t bCond(uint8_t condition);
    size_t b();
    void patchB(size_t index, size_t target);
    void patchBCond(size_t index, size_t target);

    void adr(uint8_t rd, int32_t offset);
    void patchAdr(size_t index, int32_t offset);
    void svc(uint16_t imm = 0);

    const std::vector<uint32_t>& code() const;
    std::vector<uint8_t> bytes() const;
};

}
