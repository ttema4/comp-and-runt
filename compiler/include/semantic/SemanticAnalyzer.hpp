#pragma once
#include "parser/AST.hpp"
#include "Scope.hpp"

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
        Scope *currentScope;
        Type *currentFunctionReturnType;
        std::vector<std::unique_ptr<FunctionDecl> > builtinFunctions;
        std::vector<std::unique_ptr<Scope> > scopeStorage;
        std::vector<std::unique_ptr<Type>> typeStorage;

        static void error(int line, const std::string &message);

        // Visiting helpers
        void registerBuiltins();

        Type *analyzeExpression(Expression *expr);

        void analyzeStatement(Statement *stmt);

        void analyzeBlock(BlockStmt *block);

        static bool canAssign(Type *target, Type *value);

        static Type *unifyBinaryTypes(Type *left, Type *right, int line);

    public:
        SemanticAnalyzer();

        /**
         * Entry point for semantic analysis.
         * Throws std::runtime_error on semantic error.
         */
        void analyze(Program *program);
    };
} // namespace Compiler
