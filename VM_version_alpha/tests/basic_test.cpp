#include <iostream>
#include <vector>
#include <cassert>
#include <cstring>
#include "vm/Interpreter.hpp"
#include "vm/Stack.hpp"
#include "vm/VirtualMachine.hpp"

using namespace VM;

// Helper to push int64 into bytecode vector (Little-Endian)
void emit64(std::vector<uint8_t>& code, int64_t val) {
    uint8_t bytes[8];
    std::memcpy(bytes, &val, 8);
    for (int i = 0; i < 8; ++i) code.push_back(bytes[i]);
}

void test_math_add() {
    std::cout << "[Test] Math ADD (5 + 10)... ";

    // Program:
    // LOAD_CONST 5
    // LOAD_CONST 10
    // ADD
    // HALT
    
    Function func;
    func.id = 0;
    func.argsCount = 0;
    func.localsCount = 0;
    
    func.code.push_back(static_cast<uint8_t>(OpCode::LOAD_CONST));
    emit64(func.code, 5);
    
    func.code.push_back(static_cast<uint8_t>(OpCode::LOAD_CONST));
    emit64(func.code, 10);
    
    func.code.push_back(static_cast<uint8_t>(OpCode::ADD));
    func.code.push_back(static_cast<uint8_t>(OpCode::HALT));

    // Setup Environment
    Program prog;
    prog.entryPoint = 0;
    prog.functions.push_back(func);

    Heap heap;
    ExecutionContext ctx(&heap, &prog);
    Interpreter interpreter;

    // Run
    interpreter.run(ctx);

    // Verify
    assert(ctx.stack.size() == 1);
    assert(ctx.stack.peek().asInt() == 15);
    
    std::cout << "PASSED" << std::endl;
}

void test_intrinsic_sqrt() {
    std::cout << "[Test] Intrinsic SQRT(144)... ";

    // Program:
    // LOAD_CONST 144
    // SQRT
    // HALT

    Function func;
    func.id = 0;
    
    func.code.push_back(static_cast<uint8_t>(OpCode::LOAD_CONST));
    emit64(func.code, 144);
    
    func.code.push_back(static_cast<uint8_t>(OpCode::SQRT));
    func.code.push_back(static_cast<uint8_t>(OpCode::HALT));

    Program prog;
    prog.entryPoint = 0;
    prog.functions.push_back(func);

    Heap heap;
    ExecutionContext ctx(&heap, &prog);
    Interpreter interpreter;

    interpreter.run(ctx);

    assert(ctx.stack.size() == 1);
    assert(ctx.stack.peek().asInt() == 12);

    std::cout << "PASSED" << std::endl;
}

void test_sub_negative() {
    std::cout << "[Test] Math SUB (10 - 20)... ";

    Function func;
    func.id = 0;
    
    func.code.push_back(static_cast<uint8_t>(OpCode::LOAD_CONST));
    emit64(func.code, 10);
    
    func.code.push_back(static_cast<uint8_t>(OpCode::LOAD_CONST));
    emit64(func.code, 20);
    
    func.code.push_back(static_cast<uint8_t>(OpCode::SUB)); // 10 - 20
    func.code.push_back(static_cast<uint8_t>(OpCode::HALT));

    Program prog;
    prog.entryPoint = 0;
    prog.functions.push_back(func);

    Heap heap;
    ExecutionContext ctx(&heap, &prog);
    Interpreter interpreter;

    interpreter.run(ctx);

    assert(ctx.stack.size() == 1);
    assert(ctx.stack.peek().asInt() == -10);

    std::cout << "PASSED" << std::endl;
}

int main() {
    std::cout << "Running Unit Tests..." << std::endl;
    
    try {
        test_math_add();
        test_sub_negative();
        test_intrinsic_sqrt();
    } catch (const std::exception& e) {
        std::cerr << "FAILED with exception: " << e.what() << std::endl;
        return 1;
    }

    std::cout << "All tests passed!" << std::endl;
    return 0;
}
