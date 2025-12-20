#pragma once
#include <string>
#include <cstdio>

namespace Compiler {
    enum TokenType {
        TOKEN_EOF = 0, // end of file
        TOKEN_IDENTIFIER, // variable or function name
        TOKEN_INT_LITERAL, // integer number

        // keywords
        KW_VOID, KW_INT, KW_LONG, KW_BOOL, KW_ANY,
        KW_IF, KW_ELSE, KW_WHILE, KW_FOR, KW_RETURN,
        KW_NEW, KW_TRUE, KW_FALSE,

        // operators
        OP_PLUS, // +
        OP_MINUS, // -
        OP_MUL, // *
        OP_DIV, // /
        OP_MOD, // %
        OP_ASSIGN, // =
        OP_EQ, // ==
        OP_NE, // !=
        OP_LT, // <
        OP_GT, // >
        OP_LE, // <=
        OP_GE, // >=
        OP_LAND, // &&
        OP_LOR,  // ||

        // symbols
        LPAREN, // (
        RPAREN, // )
        LBRACE, // {
        RBRACE, // }
        LBRACKET, // [
        RBRACKET, // ]
        SEMICOLON, // ;
        COMMA, // ,

        TOKEN_UNKNOWN // unrecognized character
    };

    // structure to store information about a specific token
    struct Token {
        TokenType type;
        std::string text;
        long long intValue; // all numbers are long (int64) under the hood
        int line;

        Token() : type(TOKEN_UNKNOWN), intValue(0), line(0) {
        }

        // prints token information to the console
        void print() const {
            printf("[Line %d] Token: %d | Text: '%s' | Val: %lld\n",
                   line, type, text.c_str(), intValue);
        }
    };
} // namespace Compiler
