#include <gtest/gtest.h>
#include "tokenizer/Tokenizer.hpp"
#include "parser/Parser.hpp"
#include "semantic/SemanticAnalyzer.hpp"
#include "codegen/Generator.hpp"

using namespace Compiler;

TEST(IntegrationTest, FullMathProgram) {
    std::string source =
        "int square(int n) { return n * n; }"
        "int main() {"
        "  int a = 5;"
        "  int res = square(a) + 10;"
        "  print(res);"
        "  return 0;"
        "}";

    EXPECT_NO_THROW({
        Tokenizer tokenizer(source.c_str());
        Parser parser(tokenizer);
        auto program = parser.parse();

        SemanticAnalyzer analyzer;
        analyzer.analyze(program.get());

        Generator gen;
        gen.generate(program.get(), "math_test.bin");
    });
}

TEST(IntegrationTest, DeeplyNestedControlFlow) {
    std::string code =
        "void main() {"
        "  int i = 0;"
        "  while (i < 10) {"
        "    for (int j = 0; j < 5; j = j + 1) {"
        "      if (i + j == 7) { print(i); } else { print(j); }"
        "    }"
        "    i = i + 1;"
        "  }"
        "}";

    Tokenizer tokenizer(code.c_str());
    Parser parser(tokenizer);
    auto program = parser.parse();

    SemanticAnalyzer analyzer;
    ASSERT_NO_THROW(analyzer.analyze(program.get()));

    Generator gen;
    gen.generate(program.get(), "nested_test.bin");
    ASSERT_TRUE(std::filesystem::exists("nested_test.bin"));
}

TEST(IntegrationTest, RecursionFactorial) {
    std::string source =
        "int fact(int n) {"
        "  if (n <= 1) { return 1; }"
        "  return n * fact(n - 1);"
        "}"
        "void main() { print(fact(5)); }";

    EXPECT_NO_THROW({
        Tokenizer tokenizer(source.c_str());
        Parser parser(tokenizer);
        auto program = parser.parse();
        SemanticAnalyzer analyzer;
        analyzer.analyze(program.get());
        Generator gen;
        gen.generate(program.get(), "fact.bin");
    });
}

TEST(IntegrationTest, ArrayElementAssignment) {
    std::string source =
        "void main() {"
        "  int[] a = new int[2];"
        "  a[0] = 5; a[1] = a[0] + 1;"
        "  print(a[1]);"
        "}";

    EXPECT_NO_THROW({
        Tokenizer tokenizer(source.c_str());
        Parser parser(tokenizer);
        auto program = parser.parse();
        SemanticAnalyzer analyzer;
        analyzer.analyze(program.get());
        Generator gen;
        gen.generate(program.get(), "array_assign.bin");
    });
}