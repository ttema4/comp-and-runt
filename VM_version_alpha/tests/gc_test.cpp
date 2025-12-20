#include <iostream>
#include <vector>
#include <cassert>
#include <cstring>
#include <functional>
#include "vm/Interpreter.hpp"
#include "vm/Stack.hpp"
#include "vm/VirtualMachine.hpp"

using namespace VM;

void emit64(std::vector<uint8_t>& code, int64_t val) {
    uint8_t bytes[8];
    std::memcpy(bytes, &val, 8);
    for (int i = 0; i < 8; ++i) code.push_back(bytes[i]);
}

void emit16(std::vector<uint8_t>& code, uint16_t val) {
    uint8_t bytes[2];
    std::memcpy(bytes, &val, 2);
    for (int i = 0; i < 2; ++i) code.push_back(bytes[i]);
}

void test_gc_stress() {
    std::cout << "[Test] GC Stress (Mark and Sweep)... ";

    // We want to create MANY arrays.
    // Threshold is 10. Let's create 50.
    // Loop:
    //   NEW_ARR 5
    //   POP (Forget it immediately)
    // End Loop
    // Finally: Check Heap Size. It should be small (around threshold + margin).

    Function func;
    func.id = 0;
    func.argsCount = 0;
    func.localsCount = 1; // Loop counter

    // i = 0
    func.code.push_back((uint8_t)OpCode::LOAD_CONST); emit64(func.code, 0);
    func.code.push_back((uint8_t)OpCode::STORE_VAR); emit16(func.code, 0);

    // Loop Start
    size_t loopStart = func.code.size();
    
    // Check if i < 50
    func.code.push_back((uint8_t)OpCode::LOAD_VAR); emit16(func.code, 0);
    func.code.push_back((uint8_t)OpCode::LOAD_CONST); emit64(func.code, 50);
    func.code.push_back((uint8_t)OpCode::CMP_LT);
    
    // If false (0), Jump to End
    func.code.push_back((uint8_t)OpCode::JZ); 
    // We'll patch this jump offset later
    size_t jumpPatchOffset = func.code.size(); 
    func.code.push_back(0); func.code.push_back(0); func.code.push_back(0); func.code.push_back(0);
    
    // Body:
    // Create Garbage: NEW_ARR 5 (Just a small array)
    func.code.push_back((uint8_t)OpCode::LOAD_CONST); emit64(func.code, 5);
    func.code.push_back((uint8_t)OpCode::NEW_ARR);
    // Pop it (make it garbage)
    func.code.push_back((uint8_t)OpCode::POP);

    // Increment i
    func.code.push_back((uint8_t)OpCode::LOAD_VAR); emit16(func.code, 0);
    func.code.push_back((uint8_t)OpCode::LOAD_CONST); emit64(func.code, 1);
    func.code.push_back((uint8_t)OpCode::ADD);
    func.code.push_back((uint8_t)OpCode::STORE_VAR); emit16(func.code, 0);

    // Jump back to Start
    func.code.push_back((uint8_t)OpCode::JMP);
    int32_t backJump = static_cast<int32_t>(loopStart) - static_cast<int32_t>(func.code.size()) - 4;
    uint8_t* bytes = reinterpret_cast<uint8_t*>(&backJump);
    func.code.push_back(bytes[0]); func.code.push_back(bytes[1]); func.code.push_back(bytes[2]); func.code.push_back(bytes[3]);

    // Patch JZ (Exit)
    size_t exitOffset = func.code.size();
    int32_t fwdJump = static_cast<int32_t>(exitOffset) - static_cast<int32_t>(jumpPatchOffset) - 4; // Relative to instruction end
    
    bytes = reinterpret_cast<uint8_t*>(&fwdJump);
    func.code[jumpPatchOffset] = bytes[0];
    func.code[jumpPatchOffset+1] = bytes[1];
    func.code[jumpPatchOffset+2] = bytes[2];
    func.code[jumpPatchOffset+3] = bytes[3];

    func.code.push_back((uint8_t)OpCode::HALT);

    Program prog;
    prog.entryPoint = 0;
    prog.functions.push_back(func);

    Heap heap;
    // Configure Heap for Testing
    heap.gcThreshold = 10;
    heap.gcVerbose = true;

    ExecutionContext ctx(&heap, &prog);
    Interpreter interpreter;

    std::cout << "\n[Test] Running GC Stress Loop (50 allocations, Threshold=10)..." << std::endl;
    interpreter.run(ctx);

    size_t finalCount = heap.getObjectCount();
    std::cout << "[Test] Final Heap Object Count: " << finalCount << std::endl;

    // With a threshold of 10, we expect GC to run frequently and keep the count low.
    // It might go slightly above 10 (e.g. 11) before the next GC triggers.
    // So 12 is a safe strict upper bound.
    assert(finalCount <= 12); 
    
    std::cout << "PASSED" << std::endl;
}

int main() {
    try {
        test_gc_stress();
    } catch (const std::exception& e) {
        std::cerr << "FAILED with exception: " << e.what() << std::endl;
        return 1;
    }
    return 0;
}