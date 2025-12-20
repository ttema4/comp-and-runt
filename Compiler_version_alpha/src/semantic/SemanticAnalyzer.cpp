#include "semantic/SemanticAnalyzer.hpp"
#include <sstream>

namespace Compiler {

SemanticAnalyzer::SemanticAnalyzer()
    : currentScope(nullptr),
      currentFunctionReturnType(nullptr) {}

void SemanticAnalyzer::error(int line, const std::string& message) {
    std::ostringstream oss;
    oss << "[Semantic Error] Line " << line << ": " << message;
    throw std::runtime_error(oss.str());
}

void SemanticAnalyzer::analyze(Program* program) {
    Scope globalScope(nullptr);
    currentScope = &globalScope;

    // Register all functions first
    for (const auto& func : program->functions) {
        Symbol sym(func->name, func->returnType.get(), true, func.get());
        if (!currentScope->define(sym)) {
            error(func->line, "Function redefinition: " + func->name);
        }
    }

    // Analyze functions
    for (const auto& func : program->functions) {
        currentFunctionReturnType = func->returnType.get();
        Scope functionScope(currentScope);
        currentScope = &functionScope;

        for (const auto& param : func->parameters) {
            Symbol paramSym(param->name, param->type.get());
            if (!currentScope->define(paramSym)) {
                error(param->line, "Duplicate parameter: " + param->name);
            }
        }

        analyzeBlock(func->body.get());
        currentScope = currentScope->getParent();
    }

    // Analyze top-level statements
    for (const auto& stmt : program->statements) {
        analyzeStatement(stmt.get());
    }
}

void SemanticAnalyzer::analyzeBlock(BlockStmt* block) {
    Scope localScope(currentScope);
    currentScope = &localScope;

    for (const auto& stmt : block->statements) {
        analyzeStatement(stmt.get());
    }

    currentScope = currentScope->getParent();
}

void SemanticAnalyzer::analyzeStatement(Statement* stmt) {
    if (auto* var = dynamic_cast<VarDeclStmt*>(stmt)) {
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

    if (auto* ret = dynamic_cast<ReturnStmt*>(stmt)) {
        if (currentFunctionReturnType == nullptr) {
            error(ret->line, "Return outside of function");
        }

        if (ret->value) {
            Type* exprType = analyzeExpression(ret->value.get());
            if (currentFunctionReturnType->isVoid()) {
                error(ret->line, "Void function cannot return a value");
            }
            if (exprType->getBaseType() != currentFunctionReturnType->getBaseType()) {
                error(ret->line, "Return type mismatch");
            }
        } else if (!currentFunctionReturnType->isVoid()) {
            error(ret->line, "Non-void function must return a value");
        }
        return;
    }

    if (auto* block = dynamic_cast<BlockStmt*>(stmt)) {
        analyzeBlock(block);
        return;
    }

    if (auto* exprStmt = dynamic_cast<ExprStmt*>(stmt)) {
        analyzeExpression(exprStmt->expression.get());
        return;
    }

    if (auto* ifStmt = dynamic_cast<IfStmt*>(stmt)) {
        analyzeExpression(ifStmt->condition.get());
        analyzeStatement(ifStmt->thenBranch.get());
        if (ifStmt->elseBranch) {
            analyzeStatement(ifStmt->elseBranch.get());
        }
        return;
    }

    if (auto* whileStmt = dynamic_cast<WhileStmt*>(stmt)) {
        analyzeExpression(whileStmt->condition.get());
        analyzeStatement(whileStmt->body.get());
        return;
    }

    if (auto* forStmt = dynamic_cast<ForStmt*>(stmt)) {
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

Type* SemanticAnalyzer::analyzeExpression(Expression* expr) {
    if (auto* var = dynamic_cast<VarExpr*>(expr)) {
        Symbol* sym = currentScope->resolve(var->name);
        if (!sym) {
            error(expr->line, "Undeclared variable: " + var->name);
        }
        return sym->type;
    }

    if (auto* call = dynamic_cast<CallExpr*>(expr)) {
        Symbol* sym = currentScope->resolve(call->name);
        if (!sym || !sym->isFunction) {
            error(expr->line, "Undefined function: " + call->name);
        }

        FunctionDecl* func = sym->functionDecl;
        if (func->parameters.size() != call->arguments.size()) {
            error(expr->line, "Argument count mismatch in call to " + call->name);
        }

        for (const auto & argument : call->arguments) {
            analyzeExpression(argument.get());
        }

        return func->returnType.get();
    }

    if (auto* assign = dynamic_cast<AssignExpr*>(expr)) {
        Type* lhs = analyzeExpression(assign->target.get());
        Type* rhs = analyzeExpression(assign->value.get());
        if (lhs->getBaseType() != rhs->getBaseType()) {
            error(expr->line, "Type mismatch in assignment");
        }
        return lhs;
    }

    if (auto* bin = dynamic_cast<BinaryExpr*>(expr)) {
        Type* left = analyzeExpression(bin->left.get());
        Type* right = analyzeExpression(bin->right.get());
        if (left->getBaseType() != right->getBaseType()) {
            error(expr->line, "Type mismatch in binary expression");
        }
        return left;
    }

    if (auto* lit = dynamic_cast<IntLiteralExpr*>(expr)) {
        static Type intType(0, KW_LONG);
        return &intType;
    }

    if (auto* bl = dynamic_cast<BoolLiteralExpr*>(expr)) {
        static Type boolType(0, KW_BOOL);
        return &boolType;
    }

    return nullptr;
}

} // namespace Compiler
