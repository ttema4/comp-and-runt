#include <gtest/gtest.h>
#include "semantic/SemanticAnalyzer.hpp"
#include "parser/Parser.hpp"
#include "tokenizer/Tokenizer.hpp"

using namespace Compiler;

TEST(SemanticTest, VariableShadowing) {
    const char* source = "int x = 1; void f() { int x = 2; print(x); }";
    Tokenizer tokenizer(source);
    Parser parser(tokenizer);
    auto program = parser.parse();

    SemanticAnalyzer analyzer;
    EXPECT_NO_THROW(analyzer.analyze(program.get()));
}

TEST(SemanticTest, InvalidFunctionCall) {
    const char* source = "void f(int a) {} void main() { f(1, 2); }"; // Ошибка: лишний аргумент
    Tokenizer tokenizer(source);
    Parser parser(tokenizer);
    auto program = parser.parse();

    SemanticAnalyzer analyzer;
    EXPECT_THROW(analyzer.analyze(program.get()), std::runtime_error);
}

TEST(SemanticTest, ReturnTypeCheck) {
    const char* source = "int test() { return true; }"; // Ошибка: bool вместо int
    Tokenizer tokenizer(source);
    Parser parser(tokenizer);
    auto program = parser.parse();

    SemanticAnalyzer analyzer;
    EXPECT_THROW(analyzer.analyze(program.get()), std::runtime_error);
}

TEST(SemanticTest, UndefinedVariable) {
    const char* source = "void main() { x = 5; }"; // x не объявлена
    Tokenizer tokenizer(source);
    Parser parser(tokenizer);
    auto program = parser.parse();
    SemanticAnalyzer analyzer;
    EXPECT_THROW(analyzer.analyze(program.get()), std::runtime_error);
}

TEST(SemanticTest, TypeMismatchAssignment) {
    const char* source = "void main() { int x = true; }"; // Нельзя присвоить bool в int
    Tokenizer tokenizer(source);
    Parser parser(tokenizer);
    auto program = parser.parse();
    SemanticAnalyzer analyzer;
    EXPECT_THROW(analyzer.analyze(program.get()), std::runtime_error);
}

TEST(SemanticTest, DuplicateFunction) {
    const char* source = "void f() {} void f() {}"; // Переопределение
    Tokenizer tokenizer(source);
    Parser parser(tokenizer);
    auto program = parser.parse();
    SemanticAnalyzer analyzer;
    EXPECT_THROW(analyzer.analyze(program.get()), std::runtime_error);
}