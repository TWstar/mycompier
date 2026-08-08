#include "lex.h"

#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

class Parser {
public:
    explicit Parser(std::vector<Token> tokens) : tokens_(std::move(tokens)) {}

    ProgramNode parseProgram() {
        expect(TokenKind::KwInt, "expected 'int' before function name");
        Token name = expect(TokenKind::Identifier, "expected function name");
        expect(TokenKind::LParen, "expected '('");
        expect(TokenKind::RParen, "this mini compiler only supports functions without parameters");
        FunctionNode function{name.text, parseBlock()};
        expect(TokenKind::End, "unexpected token after function");
        return ProgramNode{std::move(function)};
    }

private:
    std::vector<std::unique_ptr<StmtNode>> parseBlock() {
        expect(TokenKind::LBrace, "expected '{'");
        std::vector<std::unique_ptr<StmtNode>> statements;
        while (!check(TokenKind::RBrace)) {
            statements.push_back(parseStatement());
        }
        expect(TokenKind::RBrace, "expected '}'");
        return statements;
    }

    std::unique_ptr<StmtNode> parseStatement() {
        if (match(TokenKind::KwInt)) {
            Token name = expect(TokenKind::Identifier, "expected variable name");
            auto stmt = std::make_unique<StmtNode>();
            stmt->kind = "var";
            stmt->name = name.text;
            if (match(TokenKind::Assign)) {
                stmt->expr = parseExpression();
            }
            expect(TokenKind::Semicolon, "expected ';' after declaration");
            return stmt;
        }
        if (match(TokenKind::KwReturn)) {
            auto stmt = std::make_unique<StmtNode>();
            stmt->kind = "return";
            stmt->expr = parseExpression();
            expect(TokenKind::Semicolon, "expected ';' after return");
            return stmt;
        }
        if (match(TokenKind::KwIf)) {
            auto stmt = std::make_unique<StmtNode>();
            stmt->kind = "if";
            expect(TokenKind::LParen, "expected '(' after if");
            stmt->condition = parseExpression();
            expect(TokenKind::RParen, "expected ')' after if condition");
            stmt->thenBody = parseBlock();
            if (match(TokenKind::KwElse)) {
                stmt->elseBody = parseBlock();
            }
            return stmt;
        }
        if (match(TokenKind::KwWhile)) {
            auto stmt = std::make_unique<StmtNode>();
            stmt->kind = "while";
            expect(TokenKind::LParen, "expected '(' after while");
            stmt->condition = parseExpression();
            expect(TokenKind::RParen, "expected ')' after while condition");
            stmt->thenBody = parseBlock();
            return stmt;
        }
        Token name = expect(TokenKind::Identifier, "expected statement");
        auto stmt = std::make_unique<StmtNode>();
        stmt->kind = "assign";
        stmt->name = name.text;
        expect(TokenKind::Assign, "expected '=' in assignment");
        stmt->expr = parseExpression();
        expect(TokenKind::Semicolon, "expected ';' after assignment");
        return stmt;
    }

    std::unique_ptr<ExprNode> parseExpression() { return parseEquality(); }

    std::unique_ptr<ExprNode> parseEquality() {
        auto node = parseRelational();
        while (match(TokenKind::Equal) || match(TokenKind::NotEqual)) {
            std::string op = previous().text;
            auto rhs = parseRelational();
            node = makeBinary(op, std::move(node), std::move(rhs));
        }
        return node;
    }

    std::unique_ptr<ExprNode> parseRelational() {
        auto node = parseAdditive();
        while (match(TokenKind::Less) || match(TokenKind::LessEqual) || match(TokenKind::Greater) || match(TokenKind::GreaterEqual)) {
            std::string op = previous().text;
            auto rhs = parseAdditive();
            node = makeBinary(op, std::move(node), std::move(rhs));
        }
        return node;
    }

    std::unique_ptr<ExprNode> parseAdditive() {
        auto node = parseMultiplicative();
        while (match(TokenKind::Plus) || match(TokenKind::Minus)) {
            std::string op = previous().text;
            auto rhs = parseMultiplicative();
            node = makeBinary(op, std::move(node), std::move(rhs));
        }
        return node;
    }

    std::unique_ptr<ExprNode> parseMultiplicative() {
        auto node = parseUnary();
        while (match(TokenKind::Star) || match(TokenKind::Slash) || match(TokenKind::Percent)) {
            std::string op = previous().text;
            auto rhs = parseUnary();
            node = makeBinary(op, std::move(node), std::move(rhs));
        }
        return node;
    }

    std::unique_ptr<ExprNode> parseUnary() {
        if (match(TokenKind::Minus)) {
            auto zero = std::make_unique<ExprNode>();
            zero->kind = "number";
            zero->value = "0";
            return makeBinary("-", std::move(zero), parseUnary());
        }
        if (match(TokenKind::Number)) {
            auto node = std::make_unique<ExprNode>();
            node->kind = "number";
            node->value = previous().text;
            return node;
        }
        if (match(TokenKind::Identifier)) {
            auto node = std::make_unique<ExprNode>();
            node->kind = "variable";
            node->value = previous().text;
            return node;
        }
        if (match(TokenKind::LParen)) {
            auto node = parseExpression();
            expect(TokenKind::RParen, "expected ')'");
            return node;
        }
        fail("expected expression");
        return nullptr;
    }

    std::unique_ptr<ExprNode> makeBinary(std::string op, std::unique_ptr<ExprNode> left, std::unique_ptr<ExprNode> right) {
        auto node = std::make_unique<ExprNode>();
        node->kind = "binary";
        node->value = std::move(op);
        node->left = std::move(left);
        node->right = std::move(right);
        return node;
    }

    bool check(TokenKind kind) const { return tokens_[current_].kind == kind; }
    bool match(TokenKind kind) {
        if (!check(kind)) return false;
        ++current_;
        return true;
    }
    Token expect(TokenKind kind, const std::string& message) {
        if (!check(kind)) fail(message);
        return tokens_[current_++];
    }
    const Token& previous() const { return tokens_[current_ - 1]; }
    void fail(const std::string& message) const {
        const Token& token = tokens_[current_];
        throw std::runtime_error(message + " at " + std::to_string(token.line) + ":" + std::to_string(token.column));
    }

    std::vector<Token> tokens_;
    std::size_t current_ = 0;
};

static void dumpExpr(const ExprNode* node, std::ostream& out) {
    if (!node) return;
    if (node->kind == "binary") {
        out << '(';
        dumpExpr(node->left.get(), out);
        out << ' ' << node->value << ' ';
        dumpExpr(node->right.get(), out);
        out << ')';
    } else {
        out << node->value;
    }
}

static void dumpStatements(const std::vector<std::unique_ptr<StmtNode>>& statements, std::ostream& out, int indent) {
    std::string pad(indent, ' ');
    for (const auto& stmt : statements) {
        out << pad << stmt->kind;
        if (!stmt->name.empty()) out << ' ' << stmt->name;
        if (stmt->expr) { out << " = "; dumpExpr(stmt->expr.get(), out); }
        if (stmt->condition) { out << " condition "; dumpExpr(stmt->condition.get(), out); }
        out << '\n';
        dumpStatements(stmt->thenBody, out, indent + 2);
        dumpStatements(stmt->elseBody, out, indent + 2);
    }
}

ProgramNode parseMiniC(const std::vector<Token>& tokens) {
    return Parser(tokens).parseProgram();
}

std::string dumpAst(const ProgramNode& program) {
    std::ostringstream out;
    out << "function " << program.function.name << '\n';
    dumpStatements(program.function.body, out, 2);
    return out.str();
}
