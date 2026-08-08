#include "lex.h"

#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

static std::string readFile(const std::string& path) {
    std::ifstream input(path, std::ios::binary);
    if (!input) {
        throw std::runtime_error("cannot open input file: " + path);
    }
    return std::string(std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>());
}

const char* tokenKindName(TokenKind kind) {
    switch (kind) {
    case TokenKind::End: return "End";
    case TokenKind::Identifier: return "Identifier";
    case TokenKind::Number: return "Number";
    case TokenKind::KwInt: return "KwInt";
    case TokenKind::KwReturn: return "KwReturn";
    case TokenKind::KwIf: return "KwIf";
    case TokenKind::KwElse: return "KwElse";
    case TokenKind::KwWhile: return "KwWhile";
    case TokenKind::LParen: return "LParen";
    case TokenKind::RParen: return "RParen";
    case TokenKind::LBrace: return "LBrace";
    case TokenKind::RBrace: return "RBrace";
    case TokenKind::Semicolon: return "Semicolon";
    case TokenKind::Comma: return "Comma";
    case TokenKind::Plus: return "Plus";
    case TokenKind::Minus: return "Minus";
    case TokenKind::Star: return "Star";
    case TokenKind::Slash: return "Slash";
    case TokenKind::Percent: return "Percent";
    case TokenKind::Assign: return "Assign";
    case TokenKind::Equal: return "Equal";
    case TokenKind::NotEqual: return "NotEqual";
    case TokenKind::Less: return "Less";
    case TokenKind::LessEqual: return "LessEqual";
    case TokenKind::Greater: return "Greater";
    case TokenKind::GreaterEqual: return "GreaterEqual";
    }
    return "Unknown";
}

std::vector<Token> lexSource(const std::string& source) {
    std::vector<Token> tokens;
    int line = 1;
    int column = 1;
    std::size_t i = 0;

    auto push = [&](TokenKind kind, const std::string& text, int tokenLine, int tokenColumn) {
        tokens.push_back(Token{kind, text, tokenLine, tokenColumn});
    };

    while (i < source.size()) {
        char c = source[i];
        if (c == ' ' || c == '\t' || c == '\r') {
            ++i;
            ++column;
            continue;
        }
        if (c == '\n') {
            ++i;
            ++line;
            column = 1;
            continue;
        }
        if (c == '/' && i + 1 < source.size() && source[i + 1] == '/') {
            i += 2;
            column += 2;
            while (i < source.size() && source[i] != '\n') {
                ++i;
                ++column;
            }
            continue;
        }
        if (c == '/' && i + 1 < source.size() && source[i + 1] == '*') {
            i += 2;
            column += 2;
            bool closed = false;
            while (i + 1 < source.size()) {
                if (source[i] == '*' && source[i + 1] == '/') {
                    i += 2;
                    column += 2;
                    closed = true;
                    break;
                }
                if (source[i] == '\n') {
                    ++line;
                    column = 1;
                } else {
                    ++column;
                }
                ++i;
            }
            if (!closed) {
                throw std::runtime_error("unterminated block comment");
            }
            continue;
        }
        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_') {
            int tokenLine = line;
            int tokenColumn = column;
            std::size_t start = i;
            while (i < source.size() && ((source[i] >= 'a' && source[i] <= 'z') ||
                   (source[i] >= 'A' && source[i] <= 'Z') || (source[i] >= '0' && source[i] <= '9') || source[i] == '_')) {
                ++i;
                ++column;
            }
            std::string text = source.substr(start, i - start);
            if (text == "int") push(TokenKind::KwInt, text, tokenLine, tokenColumn);
            else if (text == "return") push(TokenKind::KwReturn, text, tokenLine, tokenColumn);
            else if (text == "if") push(TokenKind::KwIf, text, tokenLine, tokenColumn);
            else if (text == "else") push(TokenKind::KwElse, text, tokenLine, tokenColumn);
            else if (text == "while") push(TokenKind::KwWhile, text, tokenLine, tokenColumn);
            else push(TokenKind::Identifier, text, tokenLine, tokenColumn);
            continue;
        }
        if (c >= '0' && c <= '9') {
            int tokenLine = line;
            int tokenColumn = column;
            std::size_t start = i;
            while (i < source.size() && source[i] >= '0' && source[i] <= '9') {
                ++i;
                ++column;
            }
            push(TokenKind::Number, source.substr(start, i - start), tokenLine, tokenColumn);
            continue;
        }

        int tokenLine = line;
        int tokenColumn = column;
        auto two = [&](char expected, TokenKind twoKind, TokenKind oneKind, const char* oneText) {
            if (i + 1 < source.size() && source[i + 1] == expected) {
                push(twoKind, source.substr(i, 2), tokenLine, tokenColumn);
                i += 2;
                column += 2;
            } else {
                push(oneKind, oneText, tokenLine, tokenColumn);
                ++i;
                ++column;
            }
        };

        switch (c) {
        case '(': push(TokenKind::LParen, "(", tokenLine, tokenColumn); ++i; ++column; break;
        case ')': push(TokenKind::RParen, ")", tokenLine, tokenColumn); ++i; ++column; break;
        case '{': push(TokenKind::LBrace, "{", tokenLine, tokenColumn); ++i; ++column; break;
        case '}': push(TokenKind::RBrace, "}", tokenLine, tokenColumn); ++i; ++column; break;
        case ';': push(TokenKind::Semicolon, ";", tokenLine, tokenColumn); ++i; ++column; break;
        case ',': push(TokenKind::Comma, ",", tokenLine, tokenColumn); ++i; ++column; break;
        case '+': push(TokenKind::Plus, "+", tokenLine, tokenColumn); ++i; ++column; break;
        case '-': push(TokenKind::Minus, "-", tokenLine, tokenColumn); ++i; ++column; break;
        case '*': push(TokenKind::Star, "*", tokenLine, tokenColumn); ++i; ++column; break;
        case '/': push(TokenKind::Slash, "/", tokenLine, tokenColumn); ++i; ++column; break;
        case '%': push(TokenKind::Percent, "%", tokenLine, tokenColumn); ++i; ++column; break;
        case '=': two('=', TokenKind::Equal, TokenKind::Assign, "="); break;
        case '!':
            if (i + 1 < source.size() && source[i + 1] == '=') {
                push(TokenKind::NotEqual, "!=", tokenLine, tokenColumn);
                i += 2;
                column += 2;
            } else {
                throw std::runtime_error("unexpected '!' at " + std::to_string(line) + ":" + std::to_string(column));
            }
            break;
        case '<': two('=', TokenKind::LessEqual, TokenKind::Less, "<"); break;
        case '>': two('=', TokenKind::GreaterEqual, TokenKind::Greater, ">"); break;
        default:
            throw std::runtime_error("unexpected character '" + std::string(1, c) + "' at " + std::to_string(line) + ":" + std::to_string(column));
        }
    }

    push(TokenKind::End, "", line, column);
    return tokens;
}

void printTokens(const std::vector<Token>& tokens, std::ostream& out) {
    for (const Token& token : tokens) {
        if (token.kind == TokenKind::End) {
            continue;
        }
        out << token.line << ':' << token.column << "\t" << tokenKindName(token.kind) << "\t" << token.text << '\n';
    }
}

int main(int argc, char** argv) {
    if (argc < 2 || argc > 3) {
        std::cerr << "usage: mycompiler <input.c> [output.s]\n";
        return 2;
    }

    CompileResult result = compileSource(readFile(argv[1]));
    if (argc == 3) {
        std::ofstream output(argv[2]);
        if (!output) {
            std::cerr << "cannot open output file: " << argv[2] << '\n';
            return 1;
        }
        output << result.assembly;
    } else {
        std::cout << result.assembly;
    }
    return 0;
}
