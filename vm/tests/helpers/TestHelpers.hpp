#pragma once
#include <vector>
#include <cstdint>
#include <functional>
#include "vm/VirtualMachine.hpp"

void emit64(std::vector<uint8_t>& code, int64_t val);
void emit32(std::vector<uint8_t>& code, int32_t val);
void emit16(std::vector<uint8_t>& code, uint16_t val);
void run_test_program(const VM::Program& prog, std::function<void(VM::ExecutionContext&)> verify);
