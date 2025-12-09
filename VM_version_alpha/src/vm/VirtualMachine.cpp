#include "vm/VirtualMachine.hpp"
#include <iostream>

namespace VM {

VirtualMachine::VirtualMachine() {}
VirtualMachine::~VirtualMachine() {}

void VirtualMachine::loadProgram(const Program& prog) {
    program = prog;
    ip = 0;
}

void VirtualMachine::run() {
    std::cout << "VM Started. (Interpreter Stub)" << std::endl;
    // Main loop will go here
}

const Function& VirtualMachine::getCurrentFunction() const {
    // Stub: usually determined by callStack or current context
    return program.functions[0];
}

void VirtualMachine::executeInstruction() {
    // Switch case for opcodes
}

} // namespace VM
