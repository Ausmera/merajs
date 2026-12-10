#include "compiler.hpp"

#include "../lexer/lexer.hpp"
#include "../parser/parser.hpp"
#include "../ir/ir.hpp"
#include "../ir/optimizer.hpp"
#include "../native/arm64/native_backend.hpp"

#include <iostream>
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace merajs {

int runNativeCompiler(
    const std::string& input,
    const std::string& output
) {
    std::ifstream file(input);

    if (!file) {
        std::cerr << "Cannot open input: " << input << "\n";
        return 1;
    }

    std::stringstream buffer;
    buffer << file.rdbuf();

    try {
        Lexer lexer(buffer.str());
        auto tokens = lexer.tokenize();

        Parser parser(tokens);
        auto ast = parser.parse();

        IRGenerator generator;
        auto ir = generator.generate(ast);

        IROptimizer optimizer;
        auto optimizedIR = optimizer.optimize(ir);

        std::cout << "MeraJS Native Compiler 0.1.0\n";
        std::cout << "[MeraJS] Lexer: OK\n";
        std::cout << "[MeraJS] Parser / AST: OK\n";
        std::cout << "[MeraJS] IR generation: OK\n";
        std::cout << "[MeraJS] IR optimization: OK\n";
        std::cout << "[MeraJS] Instructions: "
                  << ir.size() << " -> "
                  << optimizedIR.size() << "\n";

        arm64::NativeBackend backend;
        std::string error;

        if (!backend.compile(optimizedIR, output, error)) {
            std::cerr << "[MeraJS] Native backend error: "
                      << error << "\n";
            return 1;
        }

        std::cout << "[MeraJS] ARM64 code generation: OK\n";
        std::cout << "[MeraJS] ELF64 generation: OK\n";
        std::cout << "[MeraJS] Build successful!\n";
        std::cout << "[MeraJS] Output: " << output << "\n";

    } catch (const std::exception& e) {
        std::cerr << "[MeraJS] Error: " << e.what() << "\n";
        return 1;
    }

    return 0;
}

}
