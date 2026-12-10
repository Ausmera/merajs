# MeraJS

Experimental JavaScript-like compiled language.

## Build

    cmake -S . -B build
    cmake --build build

## Run

    ./build/merajs examples/hello.js

## Pipeline

Lexer -> Parser -> AST -> IR -> Optimizer -> Backend -> Native executable
