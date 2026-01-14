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
        scopeStorage.push_back(std::make_unique<Scope>(nullptr));
        currentScope = scopeStorage.back().get();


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
            // function scope
            scopeStorage.push_back(std::make_unique<Scope>(currentScope));
            currentScope = scopeStorage.back().get();


            for (const auto &param: func->parameters) {
                Symbol paramSym(param->name, param->type.get());
                if (!currentScope->define(paramSym)) {
                    error(param->line, "Duplicate parameter: " + param->name);
                }
            }

            // block
            if (func->body) {
                analyzeStatement(func->body.get());
            }
            scopeStorage.push_back(std::make_unique<Scope>(currentScope));
            currentScope = scopeStorage.back().get();
        }

        // Analyze top-level statements
        for (const auto &stmt: program->statements) {
            analyzeStatement(stmt.get());
        }
    }

    void SemanticAnalyzer::analyzeBlock(BlockStmt *block) {
        scopeStorage.push_back(std::make_unique<Scope>(currentScope));
        currentScope = scopeStorage.back().get();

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
                Type *initType = analyzeExpression(var->initializer.get());
                auto varType = var->type.get();
                if (!varType->isArray() && !canAssign(var->type.get(), initType)) {
                    error(var->line, "Type mismatch in variable initializer");
                }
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
            //loop scope
            scopeStorage.push_back(std::make_unique<Scope>(currentScope));
            currentScope = scopeStorage.back().get();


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
            const Symbol *sym = currentScope->resolve(var->name);
            if (!sym) {
                error(expr->line, "Undeclared variable: " + var->name);
                return nullptr;
            }
            return sym->type;
        }

        if (auto *call = dynamic_cast<CallExpr *>(expr)) {
            const Symbol *sym = currentScope->resolve(call->name);
            if (!sym) {
                error(expr->line, "Undefined function: " + call->name);
                return nullptr;
            }
            if (!sym->isFunction) {
                error(expr->line, call->name + " is not a function");
            }

            FunctionDecl *func = sym->functionDecl;
            if (func->parameters.size() != call->arguments.size()) {
                error(expr->line, "Argument count mismatch in call to " + call->name);
            }

            for (std::size_t i = 0; i < call->arguments.size(); ++i) {
                Type *argType = analyzeExpression(call->arguments[i].get());
                // Retrieve the corresponding parameter type and check compatibility
                Type *paramType = func->parameters[i]->type.get();
                if (!canAssign(paramType, argType) && paramType->getBaseType() != KW_ANY) {
                    error(expr->line, "Type mismatch for argument " + std::to_string(i + 1) +
                                      " in call to " + call->name);
                }
            }

            return func->returnType.get();
        }

        if (auto *arr = dynamic_cast<ArrayAccessExpr *>(expr)) {
            Type *arrayType = analyzeExpression(arr->array.get());
            Type *indexType = analyzeExpression(arr->index.get());

            if (!arrayType || !arrayType->isArray()) {
                error(expr->line, "Attempt to index a non-array value");
            }

            if (!indexType || indexType->getBaseType() != KW_INT) {
                error(expr->line, "Array index must be of type int");
            }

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

        if (auto *na = dynamic_cast<NewArrayExpr *>(expr)) {
            Type *sizeType = analyzeExpression(na->size.get());

            if (sizeType->getBaseType() != KW_INT || sizeType->isArray()) {
                error(expr->line, "Array size must be int");
            }

            auto arrayType = std::make_unique<Type>(*na->elementType);
            arrayType->isArrayType = true;
            typeStorage.push_back(std::move(arrayType));

            return typeStorage.back().get();
        }

        if (dynamic_cast<IntLiteralExpr *>(expr)) {
            static const Type intType(0, KW_INT);
            return const_cast<Type *>(&intType);
        }
        if (dynamic_cast<BoolLiteralExpr *>(expr)) {
            static const Type boolType(0, KW_BOOL);
            return const_cast<Type *>(&boolType);
        }

        return nullptr;
    }


    void SemanticAnalyzer::registerBuiltins() {
        // Create fake AST nodes for builtin functions

        // void print(any)
        auto printReturnType = std::make_unique<Type>(0, KW_VOID);
        auto printFunc = std::make_unique<FunctionDecl>(0, std::move(printReturnType), "print");

        auto paramType = std::make_unique<Type>(0, KW_ANY);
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

        builtinFunctions.push_back(std::move(printFunc));

        //int len(any[])
        auto lenReturnType = std::make_unique<Type>(0, KW_INT);
        auto lenFunc = std::make_unique<FunctionDecl>(0, std::move(lenReturnType), "len");

        paramType = std::make_unique<Type>(0, KW_ANY);
        paramType->isArrayType = true;
        lenFunc->parameters.push_back(
            std::make_unique<Parameter>(0, std::move(paramType), "array")
        );

        Symbol lenSymbol("len", lenFunc->returnType.get(), true, lenFunc.get());
        currentScope->define(lenSymbol);
        builtinFunctions.push_back(std::move(lenFunc));

        // int sqrt_upper(int) or long sqrt_upper(long)
        auto sqrtReturnType = std::make_unique<Type>(0, KW_LONG);
        auto sqrtFunc = std::make_unique<FunctionDecl>(0, std::move(sqrtReturnType), "sqrt_upper");

        paramType = std::make_unique<Type>(0, KW_LONG);
        sqrtFunc->parameters.push_back(
            std::make_unique<Parameter>(0, std::move(paramType), "value")
        );

        Symbol sqrtSymbol("sqrt_upper", sqrtFunc->returnType.get(), true, sqrtFunc.get());
        currentScope->define(sqrtSymbol);
        builtinFunctions.push_back(std::move(sqrtFunc));

        // int rand(int, int)
        auto randReturnType = std::make_unique<Type>(0, KW_INT);
        auto randFunc = std::make_unique<FunctionDecl>(0, std::move(randReturnType), "rand");

        auto paramMin = std::make_unique<Type>(0, KW_INT);
        randFunc->parameters.push_back(
            std::make_unique<Parameter>(0, std::move(paramMin), "min")
        );
        auto paramMax = std::make_unique<Type>(0, KW_INT);
        randFunc->parameters.push_back(
            std::make_unique<Parameter>(0, std::move(paramMax), "max")
        );

        Symbol randSymbol("rand", randFunc->returnType.get(), true, randFunc.get());
        currentScope->define(randSymbol);
        builtinFunctions.push_back(std::move(randFunc));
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
