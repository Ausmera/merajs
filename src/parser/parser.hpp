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

        if (match("!"))
            return std::make_shared<Unary>("!", unary());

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

    ExprPtr addition() {
        auto left = multiplication();

        while (peek() == "+" || peek() == "-") {
            std::string op = take();
            auto right = multiplication();

            left = std::make_shared<Binary>(op, left, right);
        }

        return left;
    }

    ExprPtr comparison() {
        auto left = addition();

        while (peek() == "==" || peek() == "!=" ||
               peek() == "<" || peek() == ">" ||
               peek() == "<=" || peek() == ">=") {
            std::string op = take();
            auto right = addition();

            left = std::make_shared<Binary>(op, left, right);
        }

        return left;
    }

    ExprPtr logicalAnd() {
        auto left = comparison();

        while (match("&&")) {
            auto right = comparison();
            left = std::make_shared<Binary>("&&", left, right);
        }

        return left;
    }

    ExprPtr logicalOr() {
        auto left = logicalAnd();

        while (match("||")) {
            auto right = logicalAnd();
            left = std::make_shared<Binary>("||", left, right);
        }

        return left;
    }

    ExprPtr expression() {
        return logicalOr();
    }

    std::vector<StmtPtr> block() {
        expect("{");

        std::vector<StmtPtr> statements;

        while (peek() != "}") {
            if (peek() == "<EOF>")
                throw std::runtime_error("Unterminated block");

            statements.push_back(statement());
        }

        expect("}");
        return statements;
    }

    StmtPtr statement() {
        if (match("break")) {
            match(";");
            return std::make_shared<BreakStatement>();
        }

        if (match("continue")) {
            match(";");
            return std::make_shared<ContinueStatement>();
        }
        if (match("let") || match("const") || match("var")) {
            std::string name = take();
            expect("=");

            auto result = std::make_shared<Declaration>(
                name, expression()
            );

            match(";");
            return result;
        }

        if (match("for")) {
            expect("(");

            StmtPtr initializer;
            ExprPtr condition;
            StmtPtr update;

            // Initialization
            if (!match(";")) {
                if (match("let") || match("const") || match("var")) {
                    std::string name = take();
                    expect("=");

                    initializer = std::make_shared<Declaration>(
                        name, expression()
                    );
                } else {
                    std::string name = take();
                    expect("=");

                    initializer = std::make_shared<Assignment>(
                        name, expression()
                    );
                }

                expect(";");
            }

            // Condition
            if (peek() != ";")
                condition = expression();

            expect(";");

            // Update
            if (peek() != ")") {
                std::string name = take();
                expect("=");

                update = std::make_shared<Assignment>(
                    name, expression()
                );
            }

            expect(")");

            auto body = block();

            return std::make_shared<ForStatement>(
                initializer,
                condition,
                update,
                std::move(body)
            );
        }

        if (match("while")) {
            expect("(");
            auto condition = expression();
            expect(")");

            auto body = block();

            return std::make_shared<WhileStatement>(
                condition,
                std::move(body)
            );
        }

        if (match("if")) {
            expect("(");
            auto condition = expression();
            expect(")");

            auto thenBody = block();
            std::vector<StmtPtr> elseBody;

            if (match("else")) {
                if (peek() == "if") {
                    elseBody.push_back(statement());
                } else {
                    elseBody = block();
                }
            }

            return std::make_shared<IfStatement>(
                condition,
                std::move(thenBody),
                std::move(elseBody)
            );
        }

        if (match("console")) {
            expect(".");
            expect("log");
            expect("(");

            auto value = expression();

            expect(")");
            match(";");

            return std::make_shared<Log>(value);
        }

        std::string name = take();

        if (name.empty() ||
            !(std::isalpha((unsigned char)name[0]) ||
              name[0] == '_' || name[0] == '$'))
            throw std::runtime_error(
                "Expected statement, got: " + name
            );

        expect("=");

        auto result = std::make_shared<Assignment>(
            name, expression()
        );

        match(";");
        return result;
    }

public:
    explicit Parser(std::vector<Token> t)
        : tokens(std::move(t)) {}

    std::vector<StmtPtr> parse() {
        std::vector<StmtPtr> result;

        while (peek() != "<EOF>")
            result.push_back(statement());

        return result;
    }
};

}
