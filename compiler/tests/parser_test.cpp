#include <gtest/gtest.h>
#include "parser/Parser.hpp"
#include "tokenizer/Tokenizer.hpp"

using namespace Compiler;

TEST(ParserTest, ComplexControlFlow) {
    const char* source =
        "void test() {"
        "  if (x == 0) { return; } else { while(x > 0) { x = x - 1; } }"
        "  for (int i = 0; i < 10; i = i + 1) { print(i); }"
        "}";
    Tokenizer tokenizer(source);
    Parser parser(tokenizer);

    EXPECT_NO_THROW({
        auto program = parser.parse();
        ASSERT_EQ(program->functions.size(), 1);
    });
}

TEST(ParserTest, ArrayOperations) {
    const char* source = "void main() { int[] arr = new int[5]; int x = arr[0]; }";
    Tokenizer tokenizer(source);
    Parser parser(tokenizer);

    EXPECT_NO_THROW({
        auto program = parser.parse();
    });
}

TEST(ParserTest, OperatorPrecedenceDetail) {
    const char* source = "int x = 2 + 3 * 4; int y = (2 + 3) * 4; bool b = false || true;";
    Tokenizer tokenizer(source);
    Parser parser(tokenizer);

    EXPECT_NO_THROW({
        auto program = parser.parse();
    });
}

TEST(ParserTest, DeepPrecedence) {
    const char* source = "void main() { bool b = 1 + 2 * 3 == 7; }";
    Tokenizer tokenizer(source);
    Parser parser(tokenizer);
    EXPECT_NO_THROW(parser.parse());
}

TEST(ParserTest, ErrorMissingSemicolon) {
    const char* source = "void main() { int x = 5 }"; // Нет точки с запятой
    Tokenizer tokenizer(source);
    Parser parser(tokenizer);
    EXPECT_THROW(parser.parse(), std::runtime_error);
}