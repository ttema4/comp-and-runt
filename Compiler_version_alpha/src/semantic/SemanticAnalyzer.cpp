#include "semantic/SemanticAnalyzer.hpp"
#include <sstream>

namespace Compiler {
    SemanticAnalyzer::SemanticAnalyzer()
        : currentScope(nullptr),
          currentFunctionReturnType(nullptr) {
    }

    void SemanticAnalyzer::error(int line, const std::string &message) {
        std::ostringstream oss;
        oss << "[Semantic Error] Line " << line << ": " << message;
        throw std::runtime_error(oss.str());
    }

    void SemanticAnalyzer::analyze(Program *program) {
        Scope globalScope(nullptr);
        currentScope = &globalScope;

        // Register builtin functions like print()
        registerBuiltins();

        // Register all functions first
        for (const auto &func: program->functions) {
            Symbol sym(func->name, func->returnType.get(), true, func.get());
            if (!currentScope->define(sym)) {
                error(func->line, "Function redefinition: " + func->name);
            }
        }

        // Analyze functions
        for (const auto &func: program->functions) {
            currentFunctionReturnType = func->returnType.get();
            Scope functionScope(currentScope);
            currentScope = &functionScope;

            for (const auto &param: func->parameters) {
                Symbol paramSym(param->name, param->type.get());
                if (!currentScope->define(paramSym)) {
                    error(param->line, "Duplicate parameter: " + param->name);
                }
            }

            analyzeBlock(func->body.get());
            currentScope = currentScope->getParent();
        }

        // Analyze top-level statements
        for (const auto &stmt: program->statements) {
            analyzeStatement(stmt.get());
        }
    }

    void SemanticAnalyzer::analyzeBlock(BlockStmt *block) {
        Scope localScope(currentScope);
        currentScope = &localScope;

        for (const auto &stmt: block->statements) {
            analyzeStatement(stmt.get());
        }

        currentScope = currentScope->getParent();
    }

    void SemanticAnalyzer::analyzeStatement(Statement *stmt) {
        if (auto *var = dynamic_cast<VarDeclStmt *>(stmt)) {
            if (var->type->isVoid()) {
                error(var->line, "Variable cannot be of type void");
            }

            Symbol sym(var->name, var->type.get());
            if (!currentScope->define(sym)) {
                error(var->line, "Variable redeclaration: " + var->name);
            }

            if (var->initializer) {
                analyzeExpression(var->initializer.get());
            }
            return;
        }

        if (auto *ret = dynamic_cast<ReturnStmt *>(stmt)) {
            if (currentFunctionReturnType == nullptr) {
                error(ret->line, "Return outside of function");
            }

            if (ret->value) {
                Type *exprType = analyzeExpression(ret->value.get());
                if (currentFunctionReturnType->isVoid()) {
                    error(ret->line, "Void function cannot return a value");
                }
                if (!canAssign(currentFunctionReturnType, exprType)) {
                    error(ret->line, "Return type mismatch");
                }
            } else if (!currentFunctionReturnType->isVoid()) {
                error(ret->line, "Non-void function must return a value");
            }
            return;
        }

        if (auto *block = dynamic_cast<BlockStmt *>(stmt)) {
            analyzeBlock(block);
            return;
        }

        if (auto *exprStmt = dynamic_cast<ExprStmt *>(stmt)) {
            analyzeExpression(exprStmt->expression.get());
            return;
        }

        if (auto *ifStmt = dynamic_cast<IfStmt *>(stmt)) {
            analyzeExpression(ifStmt->condition.get());
            analyzeStatement(ifStmt->thenBranch.get());
            if (ifStmt->elseBranch) {
                analyzeStatement(ifStmt->elseBranch.get());
            }
            return;
        }

        if (auto *whileStmt = dynamic_cast<WhileStmt *>(stmt)) {
            analyzeExpression(whileStmt->condition.get());
            analyzeStatement(whileStmt->body.get());
            return;
        }

        if (auto *forStmt = dynamic_cast<ForStmt *>(stmt)) {
            Scope loopScope(currentScope);
            currentScope = &loopScope;

            if (forStmt->init) analyzeStatement(forStmt->init.get());
            if (forStmt->condition) analyzeExpression(forStmt->condition.get());
            if (forStmt->increment) analyzeExpression(forStmt->increment.get());
            analyzeStatement(forStmt->body.get());

            currentScope = currentScope->getParent();
            return;
        }
    }

    Type *SemanticAnalyzer::analyzeExpression(Expression *expr) {
        if (auto *var = dynamic_cast<VarExpr *>(expr)) {
            Symbol *sym = currentScope->resolve(var->name);
            if (!sym) {
                error(expr->line, "Undeclared variable: " + var->name);
            }
            return sym->type;
        }

        if (auto *call = dynamic_cast<CallExpr *>(expr)) {
            Symbol *sym = currentScope->resolve(call->name);
            if (!sym || !sym->isFunction) {
                error(expr->line, "Undefined function: " + call->name);
            }

            FunctionDecl *func = sym->functionDecl;
            if (func->parameters.size() != call->arguments.size()) {
                error(expr->line, "Argument count mismatch in call to " + call->name);
            }

            for (const auto &argument: call->arguments) {
                analyzeExpression(argument.get());
            }

            return func->returnType.get();
        }

        if (auto* arr = dynamic_cast<ArrayAccessExpr*>(expr)) {
            Type* arrayType = analyzeExpression(arr->array.get());
            Type* indexType = analyzeExpression(arr->index.get());

            if (!arrayType || !arrayType->isArray()) {
                error(expr->line, "Attempt to index a non-array value");
            }

            if (!indexType || indexType->getBaseType() != KW_INT) {
                error(expr->line, "Array index must be of type int");
            }

            // Result type is the element type
            // return arrayType->getElementType();
            return arrayType;
        }

        if (auto *assign = dynamic_cast<AssignExpr *>(expr)) {
            Type *lhs = analyzeExpression(assign->target.get());
            Type *rhs = analyzeExpression(assign->value.get());
            if (!canAssign(lhs, rhs)) {
                error(expr->line, "Invalid assignment: cannot convert types");
            }
            return lhs;
        }

        if (auto *bin = dynamic_cast<BinaryExpr *>(expr)) {
            Type *left = analyzeExpression(bin->left.get());
            Type *right = analyzeExpression(bin->right.get());

            return unifyBinaryTypes(left, right, expr->line);
        }

        if (auto *lit = dynamic_cast<IntLiteralExpr *>(expr)) {
            static Type intType(0, KW_INT);
            return &intType;
        }

        if (auto *bl = dynamic_cast<BoolLiteralExpr *>(expr)) {
            static Type boolType(0, KW_BOOL);
            return &boolType;
        }

        return nullptr;
    }


    void SemanticAnalyzer::registerBuiltins() {
        // Create fake AST nodes for builtin functions

        // void print(any)
        auto printReturnType = std::make_unique<Type>(0, KW_VOID);
        auto printFunc = std::make_unique<FunctionDecl>(0, std::move(printReturnType), "print");

        auto paramType = std::make_unique<Type>(0, KW_LONG);
        printFunc->parameters.push_back(
            std::make_unique<Parameter>(0, std::move(paramType), "value")
        );

        // Register symbol in global scope
        Symbol printSymbol(
            "print",
            printFunc->returnType.get(),
            true,
            printFunc.get()
        );

        currentScope->define(printSymbol);

        printFunc.release();

        //int len(any[])
        auto lenReturnType = std::make_unique<Type>(0, KW_INT);
        auto lenFunc = std::make_unique<FunctionDecl>(0, std::move(lenReturnType), "len");

        paramType = std::make_unique<Type>(0, KW_INT);
        paramType->isArrayType = 1; // int[]
        lenFunc->parameters.push_back(
            std::make_unique<Parameter>(0, std::move(paramType), "array")
        );

        Symbol lenSymbol("len", lenFunc->returnType.get(), true, lenFunc.get());
        currentScope->define(lenSymbol);
        lenFunc.release();

        // int sqrt_upper(int) or long sqrt_upper(long)
        auto sqrtReturnType = std::make_unique<Type>(0, KW_LONG);
        auto sqrtFunc = std::make_unique<FunctionDecl>(0, std::move(sqrtReturnType), "sqrt_upper");

        paramType = std::make_unique<Type>(0, KW_LONG);
        sqrtFunc->parameters.push_back(
            std::make_unique<Parameter>(0, std::move(paramType), "value")
        );

        Symbol sqrtSymbol("sqrt_upper", sqrtFunc->returnType.get(), true, sqrtFunc.get());
        currentScope->define(sqrtSymbol);
        sqrtFunc.release();
    }

    bool SemanticAnalyzer::canAssign(Type *target, Type *value) {
        // Same type → OK
        if (target->getBaseType() == value->getBaseType()) {
            return true;
        }

        // int -> long widening is allowed
        if (target->getBaseType() == KW_LONG &&
            value->getBaseType() == KW_INT) {
            return true;
        }

        // Everything else is forbidden
        return false;
    }

    Type *SemanticAnalyzer::unifyBinaryTypes(Type *left, Type *right, int line) {
        TokenType l = left->getBaseType();
        TokenType r = right->getBaseType();

        // Same types
        if (l == r) {
            return left;
        }

        // int + long OR long + int -> long
        if ((l == KW_INT && r == KW_LONG) ||
            (l == KW_LONG && r == KW_INT)) {
            static Type longType(0, KW_LONG);
            return &longType;
        }

        error(line, "Type mismatch in binary expression");
        return nullptr;
    }
} // namespace Compiler
