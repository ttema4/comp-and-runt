#include "TestHelpers.hpp"
#include <cstring>
#include "vm/Interpreter.hpp"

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

void run_test_program(const VM::Program& prog, std::function<void(VM::ExecutionContext&)> verify) {
    VM::VirtualMachine vm;
    vm.loadProgram(prog);
    vm.run();
    if (vm.getMainContext()) {
        verify(*vm.getMainContext());
    }
}
