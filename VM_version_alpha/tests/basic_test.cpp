#include <iostream>
#include <vector>
#include <cassert>
#include <cstring>
#include <functional>
#include "vm/Interpreter.hpp"
#include "vm/Stack.hpp"
#include "vm/VirtualMachine.hpp"

using namespace VM;

// --- Helpers ---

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

void run_test_program(Program& prog, std::function<void(ExecutionContext&)> verify) {
    Heap heap;
    ExecutionContext ctx(&heap, &prog);
    Interpreter interpreter;
    interpreter.run(ctx);
    verify(ctx);
}

// --- Tests ---

void test_stack_ops() {
    std::cout << "[Test] Stack Ops (POP)... ";
    Function func;
    func.id = 0;
    func.argsCount = 0;
    func.localsCount = 0;

    // Push 1, Push 2, Pop -> Stack should have [1]
    func.code.push_back((uint8_t)OpCode::LOAD_CONST); emit64(func.code, 1);
    func.code.push_back((uint8_t)OpCode::LOAD_CONST); emit64(func.code, 2);
    func.code.push_back((uint8_t)OpCode::POP);
    func.code.push_back((uint8_t)OpCode::HALT);

    Program prog;
    prog.entryPoint = 0;
    prog.functions.push_back(func);

    run_test_program(prog, [](ExecutionContext& ctx) {
        assert(ctx.stack.size() == 1);
        assert(ctx.stack.peek().asInt() == 1);
    });
    std::cout << "PASSED" << std::endl;
}

void test_math_basic() {
    std::cout << "[Test] Math Basic (ADD, SUB)... ";
    Function func;
    func.id = 0;
    func.argsCount = 0;
    func.localsCount = 0;

    // 10 + 20 = 30
    func.code.push_back((uint8_t)OpCode::LOAD_CONST); emit64(func.code, 10);
    func.code.push_back((uint8_t)OpCode::LOAD_CONST); emit64(func.code, 20);
    func.code.push_back((uint8_t)OpCode::ADD);

    // 30 - 5 = 25
    func.code.push_back((uint8_t)OpCode::LOAD_CONST); emit64(func.code, 5);
    func.code.push_back((uint8_t)OpCode::SUB);
    
    func.code.push_back((uint8_t)OpCode::HALT);

    Program prog;
    prog.entryPoint = 0;
    prog.functions.push_back(func);

    run_test_program(prog, [](ExecutionContext& ctx) {
        assert(ctx.stack.size() == 1);
        assert(ctx.stack.peek().asInt() == 25);
    });
    std::cout << "PASSED" << std::endl;
}

void test_math_advanced() {
    std::cout << "[Test] Math Advanced (MUL, DIV, MOD)... ";
    Function func;
    func.id = 0;
    func.argsCount = 0;
    func.localsCount = 0;

    // 10 * 5 = 50
    func.code.push_back((uint8_t)OpCode::LOAD_CONST); emit64(func.code, 10);
    func.code.push_back((uint8_t)OpCode::LOAD_CONST); emit64(func.code, 5);
    func.code.push_back((uint8_t)OpCode::MUL);
    
    // 50 / 2 = 25
    func.code.push_back((uint8_t)OpCode::LOAD_CONST); emit64(func.code, 2);
    func.code.push_back((uint8_t)OpCode::DIV);

    // 25 % 7 = 4
    func.code.push_back((uint8_t)OpCode::LOAD_CONST); emit64(func.code, 7);
    func.code.push_back((uint8_t)OpCode::MOD);
    
    func.code.push_back((uint8_t)OpCode::HALT);

    Program prog;
    prog.entryPoint = 0;
    prog.functions.push_back(func);

    run_test_program(prog, [](ExecutionContext& ctx) {
        assert(ctx.stack.size() == 1);
        assert(ctx.stack.peek().asInt() == 4);
    });
    std::cout << "PASSED" << std::endl;
}

void test_comparisons_all() {
    std::cout << "[Test] Comparisons (EQ, NE, LT, LE, GT, GE)... ";
    Function func;
    func.id = 0;
    func.argsCount = 0;
    func.localsCount = 0;
    
    // 10 == 10 -> 1
    func.code.push_back((uint8_t)OpCode::LOAD_CONST); emit64(func.code, 10);
    func.code.push_back((uint8_t)OpCode::LOAD_CONST); emit64(func.code, 10);
    func.code.push_back((uint8_t)OpCode::CMP_EQ);

    // 10 != 5 -> 1
    func.code.push_back((uint8_t)OpCode::LOAD_CONST); emit64(func.code, 10);
    func.code.push_back((uint8_t)OpCode::LOAD_CONST); emit64(func.code, 5);
    func.code.push_back((uint8_t)OpCode::CMP_NE);

    // 5 < 10 -> 1
    func.code.push_back((uint8_t)OpCode::LOAD_CONST); emit64(func.code, 5);
    func.code.push_back((uint8_t)OpCode::LOAD_CONST); emit64(func.code, 10);
    func.code.push_back((uint8_t)OpCode::CMP_LT);

    // 10 <= 10 -> 1
    func.code.push_back((uint8_t)OpCode::LOAD_CONST); emit64(func.code, 10);
    func.code.push_back((uint8_t)OpCode::LOAD_CONST); emit64(func.code, 10);
    func.code.push_back((uint8_t)OpCode::CMP_LE);

    // 5 > 10 -> 0
    func.code.push_back((uint8_t)OpCode::LOAD_CONST); emit64(func.code, 5);
    func.code.push_back((uint8_t)OpCode::LOAD_CONST); emit64(func.code, 10);
    func.code.push_back((uint8_t)OpCode::CMP_GT);

    // 5 >= 10 -> 0
    func.code.push_back((uint8_t)OpCode::LOAD_CONST); emit64(func.code, 5);
    func.code.push_back((uint8_t)OpCode::LOAD_CONST); emit64(func.code, 10);
    func.code.push_back((uint8_t)OpCode::CMP_GE);

    func.code.push_back((uint8_t)OpCode::HALT);

    Program prog;
    prog.entryPoint = 0;
    prog.functions.push_back(func);

    run_test_program(prog, [](ExecutionContext& ctx) {
        assert(ctx.stack.size() == 6);
        int64_t ge = ctx.stack.pop().asInt(); // 0
        int64_t gt = ctx.stack.pop().asInt(); // 0
        int64_t le = ctx.stack.pop().asInt(); // 1
        int64_t lt = ctx.stack.pop().asInt(); // 1
        int64_t ne = ctx.stack.pop().asInt(); // 1
        int64_t eq = ctx.stack.pop().asInt(); // 1
        
        assert(ge == 0);
        assert(gt == 0);
        assert(le == 1);
        assert(lt == 1);
        assert(ne == 1);
        assert(eq == 1);
    });
    std::cout << "PASSED" << std::endl;
}

void test_control_flow_jmp() {
    std::cout << "[Test] Control Flow JMP... ";
    // 0: JMP +9 (5 bytes) -> Target 14
    // 5: LOAD_CONST 999 (9 bytes) (Skipped)
    // 14: LOAD_CONST 1 (9 bytes)
    // 23: HALT
    
    Function func;
    func.id = 0;
    func.argsCount = 0;
    func.localsCount = 0;
    
    func.code.push_back((uint8_t)OpCode::JMP); emit32(func.code, 9); 
    
    func.code.push_back((uint8_t)OpCode::LOAD_CONST); emit64(func.code, 999);
    func.code.push_back((uint8_t)OpCode::LOAD_CONST); emit64(func.code, 1);
    func.code.push_back((uint8_t)OpCode::HALT);

    Program prog;
    prog.entryPoint = 0;
    prog.functions.push_back(func);

    run_test_program(prog, [](ExecutionContext& ctx) {
        assert(ctx.stack.size() == 1);
        assert(ctx.stack.peek().asInt() == 1);
    });
    std::cout << "PASSED" << std::endl;
}

void test_control_flow_jz() {
    std::cout << "[Test] Control Flow JZ... ";
    // 0: LOAD_CONST 0 (9 bytes)
    // 9: JZ +9 (5 bytes) -> Target 14 + 9 = 23
    // 14: LOAD_CONST 999 (9 bytes)
    // 23: LOAD_CONST 1 (9 bytes)
    // 32: HALT
    
    Function func;
    func.id = 0;
    func.argsCount = 0;
    func.localsCount = 0;
    
    func.code.push_back((uint8_t)OpCode::LOAD_CONST); emit64(func.code, 0);
    func.code.push_back((uint8_t)OpCode::JZ); emit32(func.code, 9); 
    
    func.code.push_back((uint8_t)OpCode::LOAD_CONST); emit64(func.code, 999);
    func.code.push_back((uint8_t)OpCode::LOAD_CONST); emit64(func.code, 1);
    func.code.push_back((uint8_t)OpCode::HALT);

    Program prog;
    prog.entryPoint = 0;
    prog.functions.push_back(func);

    run_test_program(prog, [](ExecutionContext& ctx) {
        assert(ctx.stack.size() == 1);
        assert(ctx.stack.peek().asInt() == 1);
    });
    std::cout << "PASSED" << std::endl;
}

void test_arrays_basic() {
    std::cout << "[Test] Arrays Basic (NEW, SET, GET, LEN)... ";
    
    Function func;
    func.id = 0;
    func.argsCount = 0;
    func.localsCount = 1; 
    
    // NEW_ARR 5
    func.code.push_back((uint8_t)OpCode::LOAD_CONST); emit64(func.code, 5);
    func.code.push_back((uint8_t)OpCode::NEW_ARR);
    
    // STORE_VAR 0
    func.code.push_back((uint8_t)OpCode::STORE_VAR); emit16(func.code, 0);
    
    // SET_EL: arr[0] = 42
    func.code.push_back((uint8_t)OpCode::LOAD_VAR); emit16(func.code, 0); 
    func.code.push_back((uint8_t)OpCode::LOAD_CONST); emit64(func.code, 0); 
    func.code.push_back((uint8_t)OpCode::LOAD_CONST); emit64(func.code, 42); 
    func.code.push_back((uint8_t)OpCode::SET_EL);
    
    // GET_EL: val = arr[0]
    func.code.push_back((uint8_t)OpCode::LOAD_VAR); emit16(func.code, 0); 
    func.code.push_back((uint8_t)OpCode::LOAD_CONST); emit64(func.code, 0); 
    func.code.push_back((uint8_t)OpCode::GET_EL);
    
    // LEN: l = len(arr)
    func.code.push_back((uint8_t)OpCode::LOAD_VAR); emit16(func.code, 0); 
    func.code.push_back((uint8_t)OpCode::LEN);
    
    func.code.push_back((uint8_t)OpCode::HALT);

    Program prog;
    prog.entryPoint = 0;
    prog.functions.push_back(func);

    run_test_program(prog, [](ExecutionContext& ctx) {
        // Stack: [Local(Ref), 42, 5]
        assert(ctx.stack.size() == 3);
        int64_t len = ctx.stack.pop().asInt();
        int64_t val = ctx.stack.pop().asInt();
        Value ref = ctx.stack.pop();
        
        assert(val == 42);
        assert(len == 5);
        assert(ref.isRef());
    });
    std::cout << "PASSED" << std::endl;
}

void test_arrays_literal() {
    std::cout << "[Test] Arrays Literal (NEW_ARR_LIT)... ";
    
    Function func;
    func.id = 0;
    func.argsCount = 0;
    func.localsCount = 0;
    
    // Push elements: 10, 20, 30
    func.code.push_back((uint8_t)OpCode::LOAD_CONST); emit64(func.code, 10);
    func.code.push_back((uint8_t)OpCode::LOAD_CONST); emit64(func.code, 20);
    func.code.push_back((uint8_t)OpCode::LOAD_CONST); emit64(func.code, 30);
    
    // NEW_ARR_LIT 3
    func.code.push_back((uint8_t)OpCode::NEW_ARR_LIT); emit16(func.code, 3);
    
    // Check element at index 1 (should be 20)
    // Stack has [ArrayRef]
    // Duplicate ref for GET_EL (since GET_EL consumes it) - wait, no DUP opcode.
    // We'll just use it.
    
    // GET_EL: arr[1]
    func.code.push_back((uint8_t)OpCode::LOAD_CONST); emit64(func.code, 1); // idx
    func.code.push_back((uint8_t)OpCode::GET_EL);
    
    func.code.push_back((uint8_t)OpCode::HALT);

    Program prog;
    prog.entryPoint = 0;
    prog.functions.push_back(func);

    run_test_program(prog, [](ExecutionContext& ctx) {
        assert(ctx.stack.size() == 1);
        assert(ctx.stack.peek().asInt() == 20);
    });
    std::cout << "PASSED" << std::endl;
}

void test_arrays_literal_underflow() {
    std::cout << "[Test] Arrays Literal Underflow... ";
    
    Function func;
    func.id = 0;
    func.argsCount = 0;
    func.localsCount = 0;
    
    // Push only 1 element
    func.code.push_back((uint8_t)OpCode::LOAD_CONST); emit64(func.code, 10);
    
    // Try to create array of 3 elements
    func.code.push_back((uint8_t)OpCode::NEW_ARR_LIT); emit16(func.code, 3);
    func.code.push_back((uint8_t)OpCode::HALT);

    Program prog;
    prog.entryPoint = 0;
    prog.functions.push_back(func);

    bool caught = false;
    try {
        run_test_program(prog, [](ExecutionContext&){});
    } catch (const std::runtime_error& e) {
        if (std::string(e.what()) == "Stack underflow in NEW_ARR_LIT") {
            caught = true;
        }
    }
    
    assert(caught);
    std::cout << "PASSED" << std::endl;
}

void test_jump_out_of_bounds() {
    std::cout << "[Test] Jump Out of Bounds... ";
    
    Function func;
    func.id = 0;
    func.argsCount = 0;
    func.localsCount = 0;
    
    // JMP +1000 (way out of bounds)
    func.code.push_back((uint8_t)OpCode::JMP); emit32(func.code, 1000);
    func.code.push_back((uint8_t)OpCode::HALT);

    Program prog;
    prog.entryPoint = 0;
    prog.functions.push_back(func);

    bool caught = false;
    try {
        run_test_program(prog, [](ExecutionContext&){});
    } catch (const std::runtime_error& e) {
        if (std::string(e.what()) == "Jump target out of bounds") {
            caught = true;
        }
    }
    
    assert(caught);
    std::cout << "PASSED" << std::endl;
}

void test_invalid_var_access() {
    std::cout << "[Test] Invalid Variable Access... ";
    
    Function func;
    func.id = 0;
    func.argsCount = 0;
    func.localsCount = 1; // Only 1 local
    
    // Try to access local variable 5 (out of bounds)
    func.code.push_back((uint8_t)OpCode::LOAD_VAR); emit16(func.code, 5);
    func.code.push_back((uint8_t)OpCode::HALT);

    Program prog;
    prog.entryPoint = 0;
    prog.functions.push_back(func);

    bool caught = false;
    try {
        run_test_program(prog, [](ExecutionContext&){});
    } catch (const std::runtime_error& e) {
        if (std::string(e.what()) == "Invalid variable index: 5") {
            caught = true;
        }
    }
    
    assert(caught);
    std::cout << "PASSED" << std::endl;
}

void test_call_ret() {
    std::cout << "[Test] CALL/RET... ";
    
    Function mainFunc;
    mainFunc.id = 0;
    mainFunc.argsCount = 0;
    mainFunc.localsCount = 0;
    mainFunc.code.push_back((uint8_t)OpCode::CALL); emit16(mainFunc.code, 1);
    mainFunc.code.push_back((uint8_t)OpCode::HALT);
    
    Function subFunc;
    subFunc.id = 1;
    subFunc.argsCount = 0;
    subFunc.localsCount = 0;
    subFunc.code.push_back((uint8_t)OpCode::LOAD_CONST); emit64(subFunc.code, 123);
    subFunc.code.push_back((uint8_t)OpCode::RET);
    
    Program prog;
    prog.entryPoint = 0;
    prog.functions.push_back(mainFunc);
    prog.functions.push_back(subFunc);
    
    run_test_program(prog, [](ExecutionContext& ctx) {
        assert(ctx.stack.size() == 1);
        assert(ctx.stack.peek().asInt() == 123);
    });
    std::cout << "PASSED" << std::endl;
}

void test_intrinsic_sqrt() {
    std::cout << "[Test] Intrinsic SQRT(144)... ";

    Function func;
    func.id = 0;
    func.argsCount = 0;
    func.localsCount = 0;
    
    func.code.push_back(static_cast<uint8_t>(OpCode::LOAD_CONST));
    emit64(func.code, 144);
    
    func.code.push_back(static_cast<uint8_t>(OpCode::SQRT));
    func.code.push_back(static_cast<uint8_t>(OpCode::HALT));

    Program prog;
    prog.entryPoint = 0;
    prog.functions.push_back(func);

    run_test_program(prog, [](ExecutionContext& ctx) {
        assert(ctx.stack.size() == 1);
        assert(ctx.stack.peek().asInt() == 12);
    });

    std::cout << "PASSED" << std::endl;
}

void test_intrinsic_print() {
    std::cout << "[Test] Intrinsic PRINT... ";

    Function func;
    func.id = 0;
    func.argsCount = 0;
    func.localsCount = 0;
    
    // PRINT 12345
    func.code.push_back(static_cast<uint8_t>(OpCode::LOAD_CONST));
    emit64(func.code, 12345);
    func.code.push_back(static_cast<uint8_t>(OpCode::PRINT));
    
    func.code.push_back(static_cast<uint8_t>(OpCode::HALT));

    Program prog;
    prog.entryPoint = 0;
    prog.functions.push_back(func);

    // We just verify it doesn't crash. 
    // In a real test framework we might capture stdout.
    run_test_program(prog, [](ExecutionContext& ctx) {
        assert(ctx.stack.size() == 0); // PRINT consumes the value
    });

    std::cout << "PASSED" << std::endl;
}

int main() {
    std::cout << "Running Extended Unit Tests..." << std::endl;
    
    try {
        test_stack_ops();
        test_math_basic();
        test_math_advanced();
        test_comparisons_all();
        test_control_flow_jmp();
        test_control_flow_jz();
        test_arrays_basic();
        test_arrays_literal();
        test_arrays_literal_underflow();
        test_jump_out_of_bounds();
        test_invalid_var_access();
        test_call_ret();
        test_intrinsic_sqrt();
        test_intrinsic_print();
    } catch (const std::exception& e) {
        std::cerr << "FAILED with exception: " << e.what() << std::endl;
        return 1;
    }

    std::cout << "All tests passed!" << std::endl;
    return 0;
}
