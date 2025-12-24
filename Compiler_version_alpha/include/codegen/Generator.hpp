#pragma once

#include "../parser/AST.hpp"
#include "BytecodeEmitter.hpp"
#include <filesystem>
#include <unordered_map>
#include <vector>
#include <cstdint>

namespace Compiler {
    class Generator {
    public:
        // Entry point: Compiles the AST into bytecode and creates ../build/program.bin
        void generate(Program *program);

    private:
        void compileFunction(const std::string &name,
                             uint16_t id,
                             const std::vector<std::unique_ptr<Statement> > *stmts,
                             const FunctionDecl *funcDecl,
                             FunctionInfo &outFn,
                             const std::unordered_map<std::string, uint16_t> &nameToIdMap);

        void compileStatement(const Statement *stmt,
                              BytecodeEmitter &em,
                              std::unordered_map<std::string, uint16_t> &locals,
                              uint16_t &nextLocal,
                              std::unordered_map<int, std::vector<size_t> > &patches,
                              std::unordered_map<int, size_t> &labels,
                              const std::unordered_map<std::string, uint16_t> &nameToIdMap);

        void compileExpression(const Expression *expr,
                               BytecodeEmitter &em,
                               std::unordered_map<std::string, uint16_t> &locals,
                               uint16_t &nextLocal,
                               std::unordered_map<int, std::vector<size_t> > &patches,
                               std::unordered_map<int, size_t> &labels,
                               const std::unordered_map<std::string, uint16_t> &nameToIdMap);

        int createLabel() noexcept;

        // Resolves a label: records its current position and back-patches any jumps targeting it
        void bindLabel(int labelId,
                       BytecodeEmitter &em,
                       std::unordered_map<int, std::vector<size_t> > &patches,
                       std::unordered_map<int, size_t> &labels);

        // Cache to determine if a function return type is void or valued
        std::unordered_map<std::string, bool> functionReturns_;

        // Helper: Returns true if the expression pushes a value onto the stack
        bool exprProducesValue(const Expression *expr,
                               const std::unordered_map<std::string, uint16_t> &nameToIdMap) const;

        std::filesystem::path makeOutDir() const;

        int nextLabelId_ = 1;
    };
} // namespace Compiler
