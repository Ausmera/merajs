#include "elf_writer.hpp"

#include <fstream>
#include <sys/stat.h>
#include <vector>

namespace merajs {
namespace {

void u16(std::vector<uint8_t>& out, uint16_t v) {
    out.push_back(v & 0xFF);
    out.push_back((v >> 8) & 0xFF);
}

void u32(std::vector<uint8_t>& out, uint32_t v) {
    for (int i = 0; i < 4; ++i)
        out.push_back((v >> (i * 8)) & 0xFF);
}

void u64(std::vector<uint8_t>& out, uint64_t v) {
    for (int i = 0; i < 8; ++i)
        out.push_back((v >> (i * 8)) & 0xFF);
}

}

bool ElfWriter::writeAArch64(
    const std::string& path,
    const std::vector<uint8_t>& payload,
    uint64_t entryOffset
) {
    constexpr uint64_t BASE = 0x400000;
    constexpr uint64_t HEADER_SIZE = 64;
    constexpr uint64_t PROGRAM_HEADER_SIZE = 56;
    constexpr uint64_t PAYLOAD_OFFSET = HEADER_SIZE + PROGRAM_HEADER_SIZE;

    std::vector<uint8_t> elf;

    // ELF identification
    elf.insert(elf.end(), {
        0x7F, 'E', 'L', 'F',
        2,      // ELF64
        1,      // Little endian
        1,      // ELF version
        0,      // System V ABI
        0, 0, 0, 0, 0, 0, 0, 0
    });

    // ELF header
    u16(elf, 2);                         // ET_EXEC
    u16(elf, 183);                       // EM_AARCH64
    u32(elf, 1);                         // Version
    u64(elf, BASE + PAYLOAD_OFFSET + entryOffset);
    u64(elf, HEADER_SIZE);               // Program header offset
    u64(elf, 0);                         // Section header offset
    u32(elf, 0);                         // Flags
    u16(elf, HEADER_SIZE);
    u16(elf, PROGRAM_HEADER_SIZE);
    u16(elf, 1);                         // One program header
    u16(elf, 64);
    u16(elf, 0);
    u16(elf, 0);

    // PT_LOAD segment
    u32(elf, 1);
    u32(elf, 5);                         // Read + Execute
    u64(elf, 0);
    u64(elf, BASE);
    u64(elf, BASE);
    u64(elf, PAYLOAD_OFFSET + payload.size());
    u64(elf, PAYLOAD_OFFSET + payload.size());
    u64(elf, 0x1000);

    elf.insert(elf.end(), payload.begin(), payload.end());

    std::ofstream file(path, std::ios::binary);

    if (!file)
        return false;

    file.write(
        reinterpret_cast<const char*>(elf.data()),
        static_cast<std::streamsize>(elf.size())
    );

    file.close();

    if (!file)
        return false;

    chmod(path.c_str(), 0755);
    return true;
}

}
