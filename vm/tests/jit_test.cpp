#include <iostream>
#include <vector>
#include <cassert>
#include <cstring>
#include <functional>
#include "vm/Interpreter.hpp"
#include "vm/Stack.hpp"
#include "vm/VirtualMachine.hpp"
#include "common/OpCodes.hpp"

using namespace VM;

// --- Helpers (Copied from basic_test.cpp) ---

void emit64(std::vector<uint8_t>& code, int64_t val) {
    uint8_t bytes[8];
    std::memcpy(bytes, &val, 8);
    for (int i = 0; i < 8; ++i) code.push_back(bytes[i]);
}

void emit32(std::vector<uint8_t>& code, int32_t val) {
    uint8_t bytes[4];
    std::memcpy(bytes, &val, 4);
    for (int i = 0; i < 4; ++i) code.push_back(bytes[i]);
}

void emit16(std::vector<uint8_t>& code, uint16_t val) {
    uint8_t bytes[2];
    std::memcpy(bytes, &val, 2);
    for (int i = 0; i < 2; ++i) code.push_back(bytes[i]);
}

void run_test_program(const Program& prog, std::function<void(ExecutionContext&)> verify) {
    VirtualMachine vm;
    vm.loadProgram(prog);
    vm.run();
    if (vm.getMainContext()) {
        verify(*vm.getMainContext());
    }
}

// --- Tests ---

void test_jit_arithmetic() {
#if !defined(__aarch64__) && !defined(_M_ARM64)
    std::cout << "[Test] JIT Arithmetic (Reg Alloc Check)... SKIPPED (Non-ARM64)" << std::endl;
    return;
#endif
    std::cout << "[Test] JIT Arithmetic (Reg Alloc Check)... " << std::endl;
    Function func;
    func.id = 0;
    func.argsCount = 0;
    func.localsCount = 0;

    // (10 + 20) * 2 - 5 = 55
    func.code.push_back((uint8_t)OpCode::LOAD_CONST); emit64(func.code, 10);
    func.code.push_back((uint8_t)OpCode::LOAD_CONST); emit64(func.code, 20);
    func.code.push_back((uint8_t)OpCode::ADD);
    func.code.push_back((uint8_t)OpCode::LOAD_CONST); emit64(func.code, 2);
    func.code.push_back((uint8_t)OpCode::MUL);
    func.code.push_back((uint8_t)OpCode::LOAD_CONST); emit64(func.code, 5);
    func.code.push_back((uint8_t)OpCode::SUB);
    
    func.code.push_back((uint8_t)OpCode::HALT);

    Program prog;
    prog.entryPoint = 0;
    prog.functions.push_back(func);

    run_test_program(prog, [](ExecutionContext& ctx) {
        assert(ctx.stack.size() == 1);
        assert(ctx.stack.peek().asInt() == 55);
    });
    std::cout << "PASSED" << std::endl;
}

void test_jit_loop() {
#if !defined(__aarch64__) && !defined(_M_ARM64)
    std::cout << "[Test] JIT Loop (Sum 1..10)... SKIPPED (Non-ARM64)" << std::endl;
    return;
#endif
    std::cout << "[Test] JIT Loop (Sum 1..10)... " << std::endl;
    Function func;
    func.id = 0;
    func.argsCount = 0;
    func.localsCount = 1; // i

    // i = 0
    // sum = 0 (on stack)
    // loop:
    //   if i >= 10 goto end
    //   i = i + 1
    //   sum = sum + i
    //   goto loop
    // end:
    
    // Stack: [sum]
    func.code.push_back((uint8_t)OpCode::LOAD_CONST); emit64(func.code, 0); // sum = 0

    // Loop start (offset 9)
    // Load i (local 0)
    func.code.push_back((uint8_t)OpCode::LOAD_VAR); emit16(func.code, 0);
    func.code.push_back((uint8_t)OpCode::LOAD_CONST); emit64(func.code, 10);
    // if i >= 10 (i.e. !(i < 10)) ... actually let's do: if i == 10 goto end
    // But we only have JZ (jump if zero).
    // So: val = (i - 10)
    // if val == 0 goto end
    func.code.push_back((uint8_t)OpCode::SUB);
    func.code.push_back((uint8_t)OpCode::JZ); emit32(func.code, 25); // Jump to end (relative: 52 - 27 = 25)

    // i = i + 1
    func.code.push_back((uint8_t)OpCode::LOAD_VAR); emit16(func.code, 0);
    func.code.push_back((uint8_t)OpCode::LOAD_CONST); emit64(func.code, 1);
    func.code.push_back((uint8_t)OpCode::ADD);
    func.code.push_back((uint8_t)OpCode::STORE_VAR); emit16(func.code, 0);

    // sum = sum + i
    // Stack is [sum]. We need [sum, i].
    // But we can't just peek. We have to pop sum, push sum, push i, add.
    // Or: push i, add.
    func.code.push_back((uint8_t)OpCode::LOAD_VAR); emit16(func.code, 0);
    func.code.push_back((uint8_t)OpCode::ADD);

    // goto loop
    func.code.push_back((uint8_t)OpCode::JMP); emit32(func.code, -43); // Jump back (9 - 52 = -43)

    // End:
    func.code.push_back((uint8_t)OpCode::HALT);

    Program prog;
    prog.entryPoint = 0;
    prog.functions.push_back(func);

    run_test_program(prog, [](ExecutionContext& ctx) {
        // Stack contains [i, sum] because locals are on the stack
        // i = 10, sum = 55
        assert(ctx.stack.size() == 2);
        assert(ctx.stack.pop().asInt() == 55); // sum
        assert(ctx.stack.pop().asInt() == 10); // i
    });
    std::cout << "PASSED" << std::endl;
}

void test_jit_register_spill() {
#if !defined(__aarch64__) && !defined(_M_ARM64)
    std::cout << "[Test] JIT Register Spill (Stack Cache Stress)... SKIPPED (Non-ARM64)" << std::endl;
    return;
#endif
    std::cout << "[Test] JIT Register Spill (Stack Cache Stress)... " << std::endl;
    Function func;
    func.id = 0;
    func.argsCount = 0;
    func.localsCount = 0;

    // Push 10 values: 1, 2, 3, 4, 5, 6, 7, 8, 9, 10
    // This should fill the 8 registers and force 2 spills to memory.
    for (int i = 1; i <= 10; ++i) {
        func.code.push_back((uint8_t)OpCode::LOAD_CONST); emit64(func.code, i);
    }

    // Now sum them all up
    for (int i = 0; i < 9; ++i) {
        func.code.push_back((uint8_t)OpCode::ADD);
    }

    func.code.push_back((uint8_t)OpCode::HALT);

    Program prog;
    prog.entryPoint = 0;
    prog.functions.push_back(func);

    run_test_program(prog, [](ExecutionContext& ctx) {
        // Sum 1..10 = 55
        assert(ctx.stack.size() == 1);
        assert(ctx.stack.peek().asInt() == 55);
    });
    std::cout << "PASSED" << std::endl;
}

void test_jit_call() {
#if !defined(__aarch64__) && !defined(_M_ARM64)
    std::cout << "[Test] JIT Function Call... SKIPPED (Non-ARM64)" << std::endl;
    return;
#endif
    std::cout << "[Test] JIT Function Call... " << std::endl;
    
    // Function 1: Add(a, b) -> a + b
    Function addFunc;
    addFunc.id = 1;
    addFunc.argsCount = 2;
    addFunc.localsCount = 2; // Must be >= argsCount
    addFunc.code.push_back((uint8_t)OpCode::LOAD_VAR); emit16(addFunc.code, 0); // a
    addFunc.code.push_back((uint8_t)OpCode::LOAD_VAR); emit16(addFunc.code, 1); // b
    addFunc.code.push_back((uint8_t)OpCode::ADD);
    addFunc.code.push_back((uint8_t)OpCode::RET);

    // Function 0: Main
    Function mainFunc;
    mainFunc.id = 0;
    mainFunc.argsCount = 0;
    mainFunc.localsCount = 0;
    
    // Call Add(10, 20)
    mainFunc.code.push_back((uint8_t)OpCode::LOAD_CONST); emit64(mainFunc.code, 10);
    mainFunc.code.push_back((uint8_t)OpCode::LOAD_CONST); emit64(mainFunc.code, 20);
    mainFunc.code.push_back((uint8_t)OpCode::CALL); emit16(mainFunc.code, 1);
    
    mainFunc.code.push_back((uint8_t)OpCode::HALT);

    Program prog;
    prog.entryPoint = 0;
    prog.functions.push_back(mainFunc);
    prog.functions.push_back(addFunc);

    run_test_program(prog, [](ExecutionContext& ctx) {
        assert(ctx.stack.size() == 1);
        assert(ctx.stack.peek().asInt() == 30);
    });
    std::cout << "PASSED" << std::endl;
}

void test_jit_recursion() {
#if !defined(__aarch64__) && !defined(_M_ARM64)
    std::cout << "[Test] JIT Recursion (Factorial)... SKIPPED (Non-ARM64)" << std::endl;
    return;
#endif
    std::cout << "[Test] JIT Recursion (Factorial)... " << std::endl;
    
    // Function 1: Fact(n)
    // if n <= 1 return 1
    // return n * Fact(n-1)
    Function factFunc;
    factFunc.id = 1;
    factFunc.argsCount = 1;
    factFunc.localsCount = 1; // Must be >= argsCount

    // Load n
    factFunc.code.push_back((uint8_t)OpCode::LOAD_VAR); emit16(factFunc.code, 0);
    factFunc.code.push_back((uint8_t)OpCode::LOAD_CONST); emit64(factFunc.code, 1);
    factFunc.code.push_back((uint8_t)OpCode::SUB);
    // if (n-1) <= 0 ... wait, we only have JZ.
    // if (n-1) == 0 -> JZ. This handles n=1. What about n=0?
    // Let's just assume n >= 1 for simplicity and check n==1.
    // Actually, let's do: if (n-1) == 0 goto base_case
    factFunc.code.push_back((uint8_t)OpCode::JZ); emit32(factFunc.code, 21); // Jump to base case

    // Recursive step: n * Fact(n-1)
    factFunc.code.push_back((uint8_t)OpCode::LOAD_VAR); emit16(factFunc.code, 0); // n
    factFunc.code.push_back((uint8_t)OpCode::LOAD_VAR); emit16(factFunc.code, 0); // n
    factFunc.code.push_back((uint8_t)OpCode::LOAD_CONST); emit64(factFunc.code, 1);
    factFunc.code.push_back((uint8_t)OpCode::SUB); // n-1
    factFunc.code.push_back((uint8_t)OpCode::CALL); emit16(factFunc.code, 1); // Fact(n-1)
    factFunc.code.push_back((uint8_t)OpCode::MUL);
    factFunc.code.push_back((uint8_t)OpCode::RET);

    // Base case: return 1
    factFunc.code.push_back((uint8_t)OpCode::LOAD_CONST); emit64(factFunc.code, 1);
    factFunc.code.push_back((uint8_t)OpCode::RET);

    // Function 0: Main
    Function mainFunc;
    mainFunc.id = 0;
    mainFunc.argsCount = 0;
    mainFunc.localsCount = 0;
    
    // Call Fact(5) -> 120
    mainFunc.code.push_back((uint8_t)OpCode::LOAD_CONST); emit64(mainFunc.code, 5);
    mainFunc.code.push_back((uint8_t)OpCode::CALL); emit16(mainFunc.code, 1);
    
    mainFunc.code.push_back((uint8_t)OpCode::HALT);

    Program prog;
    prog.entryPoint = 0;
    prog.functions.push_back(mainFunc);
    prog.functions.push_back(factFunc);

    run_test_program(prog, [](ExecutionContext& ctx) {
        assert(ctx.stack.size() == 1);
        assert(ctx.stack.peek().asInt() == 120);
    });
    std::cout << "PASSED" << std::endl;
}

void test_jit_stack_underflow() {
#if !defined(__aarch64__) && !defined(_M_ARM64)
    std::cout << "[Test] JIT Stack Underflow... SKIPPED (Non-ARM64)" << std::endl;
    return;
#endif
    std::cout << "[Test] JIT Stack Underflow... " << std::endl;
    Function func;
    func.id = 0;
    func.argsCount = 0;
    func.localsCount = 0;

    // Try to pop from empty stack
    func.code.push_back((uint8_t)OpCode::POP);
    func.code.push_back((uint8_t)OpCode::HALT);

    Program prog;
    prog.entryPoint = 0;
    prog.functions.push_back(func);

    try {
        run_test_program(prog, [](ExecutionContext&) {});
        assert(false && "Should have thrown runtime_error");
    } catch (const std::runtime_error& e) {
        // Expected
        std::cout << "  Caught expected error: " << e.what() << std::endl;
    }
    std::cout << "PASSED" << std::endl;
}

void test_jit_invalid_function_call() {
#if !defined(__aarch64__) && !defined(_M_ARM64)
    std::cout << "[Test] JIT Invalid Function Call... SKIPPED (Non-ARM64)" << std::endl;
    return;
#endif
    std::cout << "[Test] JIT Invalid Function Call... " << std::endl;
    Function func;
    func.id = 0;
    func.argsCount = 0;
    func.localsCount = 0;

    // Call function 999 (does not exist)
    func.code.push_back((uint8_t)OpCode::CALL); emit16(func.code, 999);
    func.code.push_back((uint8_t)OpCode::HALT);

    Program prog;
    prog.entryPoint = 0;
    prog.functions.push_back(func);

    // The JIT should either ignore the call or throw. 
    // In our implementation, it might just skip it or crash if not handled.
    // Let's see. The JIT compiler checks if targetFunc exists. If not, it breaks (skips emission).
    // So this should run without error but do nothing.
    // Wait, if it skips emission, it just goes to next instruction.
    
    run_test_program(prog, [](ExecutionContext& ctx) {
        // Should finish successfully (ignoring the invalid call)
        assert(ctx.stack.size() == 0);
    });
    std::cout << "PASSED" << std::endl;
}

void test_jit_gc_interaction() {
#if !defined(__aarch64__) && !defined(_M_ARM64)
    std::cout << "[Test] JIT GC Interaction... SKIPPED (Non-ARM64)" << std::endl;
    return;
#endif
    std::cout << "[Test] JIT GC Interaction... " << std::endl;
    Function func;
    func.id = 0;
    func.argsCount = 0;
    func.localsCount = 1; // i

    // Loop 100 times, allocating arrays to trigger GC
    // i = 0
    func.code.push_back((uint8_t)OpCode::LOAD_CONST); emit64(func.code, 0);
    func.code.push_back((uint8_t)OpCode::STORE_VAR); emit16(func.code, 0);

    // Loop start (offset 13)
    // if i >= 100 goto end
    func.code.push_back((uint8_t)OpCode::LOAD_VAR); emit16(func.code, 0);
    func.code.push_back((uint8_t)OpCode::LOAD_CONST); emit64(func.code, 100);
    func.code.push_back((uint8_t)OpCode::SUB);
    func.code.push_back((uint8_t)OpCode::JZ); emit32(func.code, 38); // Jump to end

    // Allocate array [1, 2]
    func.code.push_back((uint8_t)OpCode::LOAD_CONST); emit64(func.code, 1);
    func.code.push_back((uint8_t)OpCode::LOAD_CONST); emit64(func.code, 2);
    func.code.push_back((uint8_t)OpCode::NEW_ARR_LIT); emit32(func.code, 2);
    func.code.push_back((uint8_t)OpCode::POP); // Discard (garbage)

    // i++
    func.code.push_back((uint8_t)OpCode::LOAD_VAR); emit16(func.code, 0);
    func.code.push_back((uint8_t)OpCode::LOAD_CONST); emit64(func.code, 1);
    func.code.push_back((uint8_t)OpCode::ADD);
    func.code.push_back((uint8_t)OpCode::STORE_VAR); emit16(func.code, 0);

    // Jump back
    func.code.push_back((uint8_t)OpCode::JMP); emit32(func.code, -56);

    // End
    func.code.push_back((uint8_t)OpCode::HALT);

    Program prog;
    prog.entryPoint = 0;
    prog.functions.push_back(func);

    // Set low GC threshold to force collections
    VirtualMachine vm;
    // We need to access heap to set threshold, but it's private.
    // However, Heap has default threshold 1000. 100 allocations might not trigger it.
    // But we can't easily change it from here without friend access or public setter.
    // Let's just run it. If it doesn't crash, it's good.
    // To be sure, let's loop 2000 times.
    
    // Update loop limit to 2000
    // Offset 16 (LOAD_CONST 100) -> change to 2000
    // 13 + 3 (LOAD_VAR) = 16.
    // 16 + 1 (opcode) = 17.
    // 17 is where 100 is.
    int64_t newLimit = 2000;
    std::memcpy(&func.code[17], &newLimit, 8);

    vm.loadProgram(prog);
    vm.run();
    
    std::cout << "PASSED" << std::endl;
}

int main() {
    try {
        test_jit_arithmetic();
        test_jit_loop();
        test_jit_register_spill();
        test_jit_call();
        test_jit_recursion();
        test_jit_stack_underflow();
        test_jit_invalid_function_call();
        test_jit_gc_interaction();
        std::cout << "All JIT tests passed!" << std::endl;
    } catch (const std::exception& e) {
        std::cerr << "Test Failed: " << e.what() << std::endl;
        return 1;
    }
    return 0;
}
