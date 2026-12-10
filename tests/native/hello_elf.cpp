#include "../../src/native/arm64/encoder.hpp"
#include "../../src/elf/elf_writer.hpp"

#include <iostream>
#include <string>
#include <vector>

int main() {
    using namespace merajs;

    const std::string message = "Hello, MeraJS!\n";

    arm64::Encoder encoder;

    // write(1, message, message_length)
    encoder.movz(0, 1);                  // x0 = stdout
    encoder.adr(1, 28);                  // x1 = address of message
    encoder.movz(2, message.size());     // x2 = length
    encoder.movz(8, 64);                 // x8 = SYS_write
    encoder.svc();

    // exit(0)
    encoder.movz(0, 0);                  // x0 = exit code
    encoder.movz(8, 93);                 // x8 = SYS_exit
    encoder.svc();

    auto payload = encoder.bytes();

    payload.insert(
        payload.end(),
        message.begin(),
        message.end()
    );

    if (!ElfWriter::writeAArch64(
        "build/hello_native",
        payload,
        0
    )) {
        std::cerr << "ELF generation failed\n";
        return 1;
    }

    std::cout << "ARM64 instructions: "
              << encoder.code().size() << "\n";

    std::cout << "Payload bytes: "
              << payload.size() << "\n";

    std::cout << "ELF generated: build/hello_native\n";

    return 0;
}
