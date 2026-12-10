#pragma once
#include "../lexer/lexer.hpp"
#include "ast.hpp"
#include <vector>
#include <string>
#include <stdexcept>
#include <cctype>
#include <memory>
#include <utility>

namespace merajs {
class Parser {
    std::vector<Token> tokens;
    size_t pos = 0;

    std::string peek() const {
        return tokens[pos].text;
    }

    std::string take() {
        return tokens[pos++].text;
    }

    bool match(const std::string& s) {
        if (peek() == s) {
            take();
            return true;
        }
        return false;
    }

    void expect(const std::string& s) {
        if (!match(s))
            throw std::runtime_error(
                "Expected '" + s + "', got '" + peek() + "'"
            );
    }

    ExprPtr primary() {
        std::string t = take();

        if (t == "(") {
            auto e = expression();
            expect(")");
            return e;
        }

        if (t.size() >= 2 &&
            (t[0] == '"' || t[0] == '\''))
            return std::make_shared<Literal>(t, true);

        if (!t.empty() &&
            std::isdigit((unsigned char)t[0]))
            return std::make_shared<Literal>(t, false);

        if (!t.empty() &&
            (std::isalpha((unsigned char)t[0]) ||
             t[0] == '_' || t[0] == '$'))
            return std::make_shared<Variable>(t);

        throw std::runtime_error("Unexpected expression: " + t);
    }

    ExprPtr unary() {
        if (match("-"))
            return std::make_shared<Unary>("-", unary());

        return primary();
    }

    ExprPtr multiplication() {
        auto left = unary();

        while (peek() == "*" || peek() == "/") {
            std::string op = take();
            auto right = unary();

            left = std::make_shared<Binary>(op, left, right);
        }

        return left;
    }

    ExprPtr expression() {
        auto left = multiplication();

        while (peek() == "+" || peek() == "-") {
            std::string op = take();
            auto right = multiplication();

            left = std::make_shared<Binary>(op, left, right);
        }

        return left;
    }

public:
    explicit Parser(std::vector<Token> t)
        : tokens(std::move(t)) {}

    std::vector<StmtPtr> parse() {
        std::vector<StmtPtr> result;

        while (peek() != "<EOF>") {
            if (match("let") || match("const") || match("var")) {
                std::string name = take();
                expect("=");

                result.push_back(
                    std::make_shared<Declaration>(
                        name, expression()
                    )
                );

                match(";");
                continue;
            }

            if (match("console")) {
                expect(".");
                expect("log");
                expect("(");

                auto value = expression();

                expect(")");

                result.push_back(
                    std::make_shared<Log>(value)
                );

                match(";");
                continue;
            }

            std::string name = take();

            if (name.empty() ||
                !(std::isalpha((unsigned char)name[0]) ||
                  name[0] == '_' || name[0] == '$'))
                throw std::runtime_error(
                    "Expected statement, got: " + name
                );

            expect("=");

            result.push_back(
                std::make_shared<Assignment>(
                    name, expression()
                )
            );

            match(";");
        }

        return result;
    }
};
}
