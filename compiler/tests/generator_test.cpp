#include <gtest/gtest.h>
#include "codegen/Generator.hpp"
#include "parser/Parser.hpp"
#include "tokenizer/Tokenizer.hpp"
#include <vector>
#include <fstream>

using namespace Compiler;

TEST(GeneratorTest, OpCodeCheck) {
    const char* source = "void main() { print(42); }";
    Tokenizer tokenizer(source);
    Parser parser(tokenizer);
    auto program = parser.parse();

    Generator gen;
    gen.generate(program.get(), "output.bin");

    std::ifstream file("output.bin", std::ios::binary);
    std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());

    bool hasPrint = false;
    bool hasLoadConst = false;
    for (auto b : bytes) {
        if (b == static_cast<uint8_t>(OpCode::PRINT)) hasPrint = true;
        if (b == static_cast<uint8_t>(OpCode::LOAD_CONST)) hasLoadConst = true;
    }
    EXPECT_TRUE(hasPrint);
    EXPECT_TRUE(hasLoadConst);
}

TEST(GeneratorTest, ArrayAndBuiltinOpCodes) {
    const char* source = "void main() { int[] a = new int[10]; a[0] = len(a); }";
    Tokenizer tokenizer(source);
    Parser parser(tokenizer);
    auto program = parser.parse();

    Generator gen;
    gen.generate(program.get(), "array_ops.bin");

    std::ifstream file("array_ops.bin", std::ios::binary);
    std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());

    auto checkOp = [&](OpCode op) {
        return std::find(bytes.begin(), bytes.end(), static_cast<uint8_t>(op)) != bytes.end();
    };

    EXPECT_TRUE(checkOp(OpCode::NEW_ARR));
    EXPECT_TRUE(checkOp(OpCode::SET_EL));
    EXPECT_TRUE(checkOp(OpCode::LEN));
}

TEST(GeneratorTest, LogicalAndLongOpCodes) {
    const char* source = "void main() { long x = 10000000000; bool b = (x > 0) && true; }";
    Tokenizer tokenizer(source);
    Parser parser(tokenizer);
    auto program = parser.parse();

    Generator gen;
    gen.generate(program.get(), "logic.bin");

    std::ifstream file("logic.bin", std::ios::binary);
    std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());

    auto has = [&](OpCode op) {
        return std::find(bytes.begin(), bytes.end(), static_cast<uint8_t>(op)) != bytes.end();
    };

    EXPECT_TRUE(has(OpCode::CMP_GT));
    // Проверка, что логическое И транслируется в JZ или специальный опкод (зависит от твоей реализации)
}