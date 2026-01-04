#include <gtest/gtest.h>
#include "tokenizer/Tokenizer.hpp"

using namespace Compiler;

TEST(TokenizerTest, AllKeywordsAndOperators) {
    const char* source = "void int long bool if else while for return new true false && || == != <= >= < > + - * / %";
    Tokenizer tokenizer(source);

    TokenType expected[] = {
        KW_VOID, KW_INT, KW_LONG, KW_BOOL, KW_IF, KW_ELSE, KW_WHILE, KW_FOR, KW_RETURN, KW_NEW, KW_TRUE, KW_FALSE,
        OP_LAND, OP_LOR, OP_EQ, OP_NE, OP_LE, OP_GE, OP_LT, OP_GT, OP_PLUS, OP_MINUS, OP_MUL, OP_DIV, OP_MOD, TOKEN_EOF
    };

    for (auto type : expected) {
        EXPECT_EQ(tokenizer.next().type, type);
    }
}

TEST(TokenizerTest, CommentsAndWhitespace) {
    const char* source = "int x; // Single line\n return x;";
    Tokenizer tokenizer(source);

    EXPECT_EQ(tokenizer.next().type, KW_INT);
    EXPECT_EQ(tokenizer.next().type, TOKEN_IDENTIFIER);
    EXPECT_EQ(tokenizer.next().type, SEMICOLON);
    EXPECT_EQ(tokenizer.next().type, KW_RETURN);
}

TEST(TokenizerTest, PositionAndUnknown) {
    const char* source = "int x = @;"; // @ — неизвестный символ
    Tokenizer tokenizer(source);

    EXPECT_EQ(tokenizer.next().type, KW_INT);
    EXPECT_EQ(tokenizer.next().type, TOKEN_IDENTIFIER);
    EXPECT_EQ(tokenizer.next().type, OP_ASSIGN);
    EXPECT_EQ(tokenizer.next().type, TOKEN_UNKNOWN);
}

TEST(TokenizerTest, MultilineLineCounter) {
    const char* source = "int x;\n\n  return x;";
    Tokenizer tokenizer(source);
    tokenizer.next(); // int
    tokenizer.next(); // x
    tokenizer.next(); // ;
    Token ret = tokenizer.next();
    EXPECT_EQ(ret.type, KW_RETURN);
    EXPECT_EQ(ret.line, 3);
}