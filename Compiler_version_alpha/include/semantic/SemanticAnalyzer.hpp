#pragma once
#include "parser/AST.hpp"
#include "Scope.hpp"
#include <stdexcept>

namespace Compiler {

    /**
     * SemanticAnalyzer performs semantic checks on the AST.
     *
     * Responsibilities:
     *  - Type checking
     *  - Scope checking
     *  - Function call validation
     *  - Return statement validation
     *  - Ensuring variables are declared before use
     */
    class SemanticAnalyzer {
    private:
        Scope* currentScope;
        Type* currentFunctionReturnType;

        void error(int line, const std::string& message);

        // Visiting helpers
        Type* analyzeExpression(Expression* expr);
        void analyzeStatement(Statement* stmt);
        void analyzeBlock(BlockStmt* block);

    public:
        SemanticAnalyzer();

        /**
         * Entry point for semantic analysis.
         * Throws std::runtime_error on semantic error.
         */
        void analyze(Program* program);
    };

} // namespace Compiler
