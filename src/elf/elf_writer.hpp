#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace merajs {

class ElfWriter {
public:
    static bool writeAArch64(
        const std::string& path,
        const std::vector<uint8_t>& payload,
        uint64_t entryOffset
    );
};

}
