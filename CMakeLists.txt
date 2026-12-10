cmake_minimum_required(VERSION 3.16)
project(MeraJS VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(merajs
    src/main.cpp
    src/lexer/lexer.cpp
    src/parser/parser.cpp
    src/ir/generator.cpp
    src/ir/optimizer.cpp
    src/compiler/compiler.cpp
    src/native/arm64/encoder.cpp
    src/native/arm64/native_backend.cpp
    src/elf/elf_writer.cpp
)

target_compile_options(merajs PRIVATE -O2)

add_executable(arm64_elf_test
    tests/native/hello_elf.cpp
    src/native/arm64/encoder.cpp
    src/elf/elf_writer.cpp
)

target_compile_options(arm64_elf_test PRIVATE -O2)
