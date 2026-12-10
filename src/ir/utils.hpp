#pragma once
#include "ir.hpp"
#include <sstream>
#include <string>

namespace merajs {
inline std::string escapeString(const std::string& value) {
    std::string out;

    for (unsigned char c : value) {
        switch (c) {
            case '\\': out += "\\\\"; break;
            case '"':  out += "\\\""; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default: out += static_cast<char>(c); break;
        }
    }

    return out;
}

inline std::string opName(Op op) {
    switch (op) {
        case Op::ConstNumber: return "CONST_NUMBER";
        case Op::ConstString: return "CONST_STRING";
        case Op::Load: return "LOAD";
        case Op::Store: return "STORE";
        case Op::Add: return "ADD";
        case Op::Sub: return "SUB";
        case Op::Mul: return "MUL";
        case Op::Div: return "DIV";
        case Op::Print: return "PRINT";
    }

    return "UNKNOWN";
}

inline std::string generateMIR(
    const std::vector<Instruction>& code
) {
    std::ostringstream out;

    for (const auto& i : code) {
        switch (i.op) {
            case Op::ConstNumber:
                out << i.result << " = CONST_NUMBER " << i.value;
                break;

            case Op::ConstString:
                out << i.result << " = CONST_STRING \""
                    << escapeString(i.value) << "\"";
                break;

            case Op::Load:
                out << i.result << " = LOAD " << i.name;
                break;

            case Op::Store:
                out << "STORE " << i.name << " " << i.a;
                break;

            case Op::Add:
            case Op::Sub:
            case Op::Mul:
            case Op::Div:
                out << i.result << " = " << opName(i.op)
                    << " " << i.a << " " << i.b;
                break;

            case Op::Print:
                out << "PRINT " << i.a;
                break;
        }

        out << '\n';
    }

    return out.str();
}
}
