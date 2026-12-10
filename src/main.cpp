#include "compiler/compiler.hpp"

#include <iostream>
#include <filesystem>
#include <string>

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cout
            << "MeraJS Native Compiler 0.1.0\n"
            << "Usage: merajs <input.js> [-o output]\n";
        return 1;
    }

    std::string input;
    std::string output;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];

        if (arg == "-o" && i + 1 < argc) {
            output = argv[++i];
        } else if (input.empty()) {
            input = arg;
        } else {
            std::cerr << "Unknown argument: " << arg << "\n";
            return 1;
        }
    }

    if (input.empty()) {
        std::cerr << "Input file is required\n";
        return 1;
    }

    if (output.empty()) {
        output =
            "build/" +
            std::filesystem::path(input).stem().string();
    }

    return merajs::runNativeCompiler(input, output);
}
