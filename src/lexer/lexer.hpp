#pragma once
#include <string>
#include <vector>
#include <stdexcept>
#include <cctype>
#include <utility>

namespace merajs {

struct Token {
    std::string text;
};

class Lexer {
    std::string src;
    size_t pos = 0;

public:
    explicit Lexer(std::string s) : src(std::move(s)) {}

    std::vector<Token> tokenize() {
        std::vector<Token> out;

        while (pos < src.size()) {
            char c = src[pos];

            if (std::isspace((unsigned char)c)) {
                ++pos;
                continue;
            }

            if (c == '/' && pos + 1 < src.size() &&
                src[pos + 1] == '/') {
                while (pos < src.size() && src[pos] != '\n')
                    ++pos;
                continue;
            }

            if (std::isalpha((unsigned char)c) ||
                c == '_' || c == '$') {
                size_t start = pos++;

                while (pos < src.size() &&
                    (std::isalnum((unsigned char)src[pos]) ||
                     src[pos] == '_' || src[pos] == '$'))
                    ++pos;

                out.push_back({src.substr(start, pos - start)});
                continue;
            }

            if (std::isdigit((unsigned char)c)) {
                size_t start = pos++;

                while (pos < src.size() &&
                    (std::isdigit((unsigned char)src[pos]) ||
                     src[pos] == '.'))
                    ++pos;

                out.push_back({src.substr(start, pos - start)});
                continue;
            }

            if (c == '"' || c == '\'') {
                char quote = c;
                size_t start = pos++;
                bool closed = false;

                while (pos < src.size()) {
                    if (src[pos] == '\\') {
                        pos += 2;
                        continue;
                    }

                    if (src[pos++] == quote) {
                        closed = true;
                        break;
                    }
                }

                if (!closed)
                    throw std::runtime_error("Unterminated string");

                out.push_back({src.substr(start, pos - start)});
                continue;
            }

            // Two-character operators.
            if (pos + 1 < src.size()) {
                std::string pair = src.substr(pos, 2);

                if (pair == "==" || pair == "!=" ||
                    pair == "<=" || pair == ">=" ||
                    pair == "&&" || pair == "||") {
                    out.push_back({pair});
                    pos += 2;
                    continue;
                }
            }

            if (std::string("+-*/=();.{}<>!").find(c) !=
                std::string::npos) {
                out.push_back({std::string(1, c)});
                ++pos;
                continue;
            }

            throw std::runtime_error(
                std::string("Unexpected character: ") + c
            );
        }

        out.push_back({"<EOF>"});
        return out;
    }
};

}
