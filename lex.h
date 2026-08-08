#pragma once

#include <iosfwd>
#include <memory>
#include <string>
#include <vector>

enum class TokenKind {
    End, Identifier, Number,
    KwInt, KwReturn, KwIf, KwElse, KwWhile,
    LParen, RParen, LBrace, RBrace, Semicolon, Comma,
    Plus, Minus, Star, Slash, Percent, Assign,
    Equal, NotEqual, Less, LessEqual, Greater, GreaterEqual
};

struct Token {
    TokenKind kind;
    std::string text;
    int line;
    int column;
};

struct ExprNode {
    std::string kind;
    std::string value;
    std::unique_ptr<ExprNode> left;
    std::unique_ptr<ExprNode> right;
};

struct StmtNode {
    std::string kind;
    std::string name;
    std::unique_ptr<ExprNode> expr;
    std::unique_ptr<ExprNode> condition;
    std::vector<std::unique_ptr<StmtNode>> thenBody;
    std::vector<std::unique_ptr<StmtNode>> elseBody;
};

struct FunctionNode {
    std::string name;
    std::vector<std::unique_ptr<StmtNode>> body;
};

struct ProgramNode {
    FunctionNode function;
};

struct CompileResult {
    std::vector<Token> tokens;
    std::string astDump;
    std::string assembly;
};

std::vector<Token> lexSource(const std::string& source);
ProgramNode parseMiniC(const std::vector<Token>& tokens);
std::string dumpAst(const ProgramNode& program);
std::string generateAssembly(const ProgramNode& program);
CompileResult compileSource(const std::string& source);
void printTokens(const std::vector<Token>& tokens, std::ostream& out);
const char* tokenKindName(TokenKind kind);
