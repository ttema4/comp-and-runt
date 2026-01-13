#include <iostream>
#include <vector>
#include <cstring>
#include <functional>
#include <gtest/gtest.h>
#include "vm/Interpreter.hpp"
#include "vm/Stack.hpp"
#include "vm/VirtualMachine.hpp"
#include "helpers/TestHelpers.hpp"

using namespace VM;

// --- Tests ---

TEST(BasicTests, StackOps) {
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
        ASSERT_EQ(ctx.stack.size(), 1);
        ASSERT_EQ(ctx.stack.peek().asInt(), 1);
    });
}

TEST(BasicTests, MathBasic) {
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
        ASSERT_EQ(ctx.stack.size(), 1);
        ASSERT_EQ(ctx.stack.peek().asInt(), 25);
    });
}

TEST(BasicTests, MathAdvanced) {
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
        ASSERT_EQ(ctx.stack.size(), 1);
        ASSERT_EQ(ctx.stack.peek().asInt(), 4);
    });
}

TEST(BasicTests, ComparisonsAll) {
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
        ASSERT_EQ(ctx.stack.size(), 6);
        int64_t ge = ctx.stack.pop().asInt(); // 0
        int64_t gt = ctx.stack.pop().asInt(); // 0
        int64_t le = ctx.stack.pop().asInt(); // 1
        int64_t lt = ctx.stack.pop().asInt(); // 1
        int64_t ne = ctx.stack.pop().asInt(); // 1
        int64_t eq = ctx.stack.pop().asInt(); // 1
        
        ASSERT_EQ(ge, 0);
        ASSERT_EQ(gt, 0);
        ASSERT_EQ(le, 1);
        ASSERT_EQ(lt, 1);
        ASSERT_EQ(ne, 1);
        ASSERT_EQ(eq, 1);
    });
}

TEST(BasicTests, ControlFlowJmp) {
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
        ASSERT_EQ(ctx.stack.size(), 1);
        ASSERT_EQ(ctx.stack.peek().asInt(), 1);
    });
}

TEST(BasicTests, ControlFlowJz) {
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
        ASSERT_EQ(ctx.stack.size(), 1);
        ASSERT_EQ(ctx.stack.peek().asInt(), 1);
    });
}

TEST(BasicTests, ArraysBasic) {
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
        ASSERT_EQ(ctx.stack.size(), 3);
        int64_t len = ctx.stack.pop().asInt();
        int64_t val = ctx.stack.pop().asInt();
        Value ref = ctx.stack.pop();
        
        ASSERT_EQ(val, 42);
        ASSERT_EQ(len, 5);
        ASSERT_TRUE(ref.isRef());
    });
}

TEST(BasicTests, ArraysLiteral) {
    Function func;
    func.id = 0;
    func.argsCount = 0;
    func.localsCount = 0;
    
    // Push elements: 10, 20, 30
    func.code.push_back((uint8_t)OpCode::LOAD_CONST); emit64(func.code, 10);
    func.code.push_back((uint8_t)OpCode::LOAD_CONST); emit64(func.code, 20);
    func.code.push_back((uint8_t)OpCode::LOAD_CONST); emit64(func.code, 30);
    
    // NEW_ARR_LIT 3
    func.code.push_back((uint8_t)OpCode::NEW_ARR_LIT); emit32(func.code, 3);
    
    // Check element at index 1 (should be 20)
    // Stack has [ArrayRef]
    
    // GET_EL: arr[1]
    func.code.push_back((uint8_t)OpCode::LOAD_CONST); emit64(func.code, 1); // idx
    func.code.push_back((uint8_t)OpCode::GET_EL);
    
    func.code.push_back((uint8_t)OpCode::HALT);

    Program prog;
    prog.entryPoint = 0;
    prog.functions.push_back(func);

    run_test_program(prog, [](ExecutionContext& ctx) {
        ASSERT_EQ(ctx.stack.size(), 1);
        ASSERT_EQ(ctx.stack.peek().asInt(), 20);
    });
}

TEST(BasicTests, ArraysLiteralUnderflow) {
    Function func;
    func.id = 0;
    func.argsCount = 0;
    func.localsCount = 0;
    
    // Push only 1 element
    func.code.push_back((uint8_t)OpCode::LOAD_CONST); emit64(func.code, 10);
    
    // Try to create array of 3 elements
    func.code.push_back((uint8_t)OpCode::NEW_ARR_LIT); emit32(func.code, 3);
    func.code.push_back((uint8_t)OpCode::HALT);

    Program prog;
    prog.entryPoint = 0;
    prog.functions.push_back(func);

    bool caught = false;
    try {
        run_test_program(prog, [](ExecutionContext&){});
    } catch (const std::runtime_error& e) {
        if (std::string(e.what()) == "Stack underflow for NEW_ARR_LIT") {
            caught = true;
        }
    }
    
    ASSERT_TRUE(caught);
}

TEST(BasicTests, JumpOutOfBounds) {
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
    
    ASSERT_TRUE(caught);
}

TEST(BasicTests, InvalidVarAccess) {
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
    
    ASSERT_TRUE(caught);
}

TEST(BasicTests, CallRet) {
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
        ASSERT_EQ(ctx.stack.size(), 1);
        ASSERT_EQ(ctx.stack.peek().asInt(), 123);
    });
}

TEST(BasicTests, IntrinsicSqrt) {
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
        ASSERT_EQ(ctx.stack.size(), 1);
        ASSERT_EQ(ctx.stack.peek().asInt(), 12);
    });
}

TEST(BasicTests, IntrinsicPrint) {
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
        ASSERT_EQ(ctx.stack.size(), 0); // PRINT consumes the value
    });
}


