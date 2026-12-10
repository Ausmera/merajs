#pragma once

#include "../../ir/ir.hpp"
#include <string>

namespace merajs::arm64 {

class NativeBackend {
public:
    bool compile(
        const std::vector<Instruction>& code,
        const std::string& output,
        std::string& error
    );
};

}
