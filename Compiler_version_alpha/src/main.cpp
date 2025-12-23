#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <sstream>

#include "tokenizer/Tokenizer.hpp"
#include "parser/Parser.hpp"
#include "parser/AST.hpp"
#include "semantic/SemanticAnalyzer.hpp"
#include "codegen/Generator.hpp"

namespace Compiler {
    // function to read file content
    std::string loadSource(const std::string &path) {
        std::ifstream file(path);
        if (!file.is_open()) {
            std::cerr << "Failed to open file: " << path << std::endl;
            exit(1);
        }
        std::stringstream ss;
        ss << file.rdbuf();
        return ss.str();
    }

    // Function to print tokens
    void tokenizeAndPrint(const std::string& sourceCode) {
        Compiler::Tokenizer tokenizer(sourceCode.c_str());
        std::vector<Compiler::Token> tokenList;

        while (true) {
            Compiler::Token t = tokenizer.next();
            tokenList.push_back(t);

            // print each token for debugging
            t.print();

            if (t.type == Compiler::TOKEN_EOF) break;

            if (t.type == Compiler::TOKEN_UNKNOWN) {
                std::cout << "[!] Unknown character on line " << t.line << ": " << t.text << std::endl;
            }
        }

        std::cout << "Successfully collected " << tokenList.size() << " tokens." << std::endl;
    }

    // Helper function to get type name as string
    std::string getTypeName(Compiler::TokenType type) {
        switch (type) {
            case Compiler::KW_INT: return "int";
            case Compiler::KW_LONG: return "long";
            case Compiler::KW_BOOL: return "bool";
            case Compiler::KW_VOID: return "void";
            default: return "unknown";
        }
    }

    // Helper function to get operator name as string
    std::string getOperatorName(Compiler::TokenType op) {
        switch (op) {
            case Compiler::OP_PLUS: return "+";
            case Compiler::OP_MINUS: return "-";
            case Compiler::OP_MUL: return "*";
            case Compiler::OP_DIV: return "/";
            case Compiler::OP_MOD: return "%";
            case Compiler::OP_ASSIGN: return "=";
            case Compiler::OP_EQ: return "==";
            case Compiler::OP_NE: return "!=";
            case Compiler::OP_LT: return "<";
            case Compiler::OP_GT: return ">";
            case Compiler::OP_LE: return "<=";
            case Compiler::OP_GE: return ">=";
            default: return "?";
        }
    }

    // Function to print AST tree with indentation
    void printAST(const Compiler::ASTNode* node, int indent = 0) {
        std::string indentStr(indent * 2, ' ');

        if (!node) {
            std::cout << indentStr << "null" << std::endl;
            return;
        }

        // Print expressions
        if (auto* expr = dynamic_cast<const Compiler::IntLiteralExpr*>(node)) {
            std::cout << indentStr << "IntLiteral(" << expr->value << ")" << std::endl;
        }
        else if (auto* expr = dynamic_cast<const Compiler::BoolLiteralExpr*>(node)) {
            std::cout << indentStr << "BoolLiteral(" << (expr->value ? "true" : "false") << ")" << std::endl;
        }
        else if (auto* expr = dynamic_cast<const Compiler::VarExpr*>(node)) {
            std::cout << indentStr << "Var(" << expr->name << ")" << std::endl;
        }
        else if (auto* expr = dynamic_cast<const Compiler::BinaryExpr*>(node)) {
            std::cout << indentStr << "Binary(" << getOperatorName(expr->op) << ")" << std::endl;
            printAST(expr->left.get(), indent + 1);
            printAST(expr->right.get(), indent + 1);
        }
        else if (auto* expr = dynamic_cast<const Compiler::UnaryExpr*>(node)) {
            std::cout << indentStr << "Unary(" << getOperatorName(expr->op) << ")" << std::endl;
            printAST(expr->operand.get(), indent + 1);
        }
        else if (auto* expr = dynamic_cast<const Compiler::CallExpr*>(node)) {
            std::cout << indentStr << "Call(" << expr->name << ")" << std::endl;
            for (const auto& arg : expr->arguments) {
                printAST(arg.get(), indent + 1);
            }
        }
        else if (auto* expr = dynamic_cast<const Compiler::ArrayAccessExpr*>(node)) {
            std::cout << indentStr << "ArrayAccess" << std::endl;
            printAST(expr->array.get(), indent + 1);
            printAST(expr->index.get(), indent + 1);
        }
        else if (auto* expr = dynamic_cast<const Compiler::ArrayLiteralExpr*>(node)) {
            std::cout << indentStr << "ArrayLiteral[" << expr->elements.size() << "]" << std::endl;
            for (const auto& elem : expr->elements) {
                printAST(elem.get(), indent + 1);
            }
        }
        else if (auto* expr = dynamic_cast<const Compiler::NewArrayExpr*>(node)) {
            std::cout << indentStr << "NewArray(" << getTypeName(expr->elementType->baseType) << "[])" << std::endl;
            printAST(expr->size.get(), indent + 1);
        }
        else if (auto* expr = dynamic_cast<const Compiler::AssignExpr*>(node)) {
            std::cout << indentStr << "Assign" << std::endl;
            printAST(expr->target.get(), indent + 1);
            printAST(expr->value.get(), indent + 1);
        }
        // Print statements
        else if (auto* stmt = dynamic_cast<const Compiler::BlockStmt*>(node)) {
            std::cout << indentStr << "Block[" << stmt->statements.size() << "]" << std::endl;
            for (const auto& s : stmt->statements) {
                printAST(s.get(), indent + 1);
            }
        }
        else if (auto* stmt = dynamic_cast<const Compiler::VarDeclStmt*>(node)) {
            std::cout << indentStr << "VarDecl(" << getTypeName(stmt->type->baseType)
                      << (stmt->type->isArray() ? "[]" : "") << " " << stmt->name << ")" << std::endl;
            if (stmt->initializer) {
                printAST(stmt->initializer.get(), indent + 1);
            }
        }
        else if (auto* stmt = dynamic_cast<const Compiler::IfStmt*>(node)) {
            std::cout << indentStr << "If" << std::endl;
            printAST(stmt->condition.get(), indent + 1);
            std::cout << indentStr << "  Then:" << std::endl;
            printAST(stmt->thenBranch.get(), indent + 2);
            if (stmt->elseBranch) {
                std::cout << indentStr << "  Else:" << std::endl;
                printAST(stmt->elseBranch.get(), indent + 2);
            }
        }
        else if (auto* stmt = dynamic_cast<const Compiler::WhileStmt*>(node)) {
            std::cout << indentStr << "While" << std::endl;
            printAST(stmt->condition.get(), indent + 1);
            printAST(stmt->body.get(), indent + 1);
        }
        else if (auto* stmt = dynamic_cast<const Compiler::ForStmt*>(node)) {
            std::cout << indentStr << "For" << std::endl;
            if (stmt->init) {
                std::cout << indentStr << "  Init:" << std::endl;
                printAST(stmt->init.get(), indent + 2);
            }
            if (stmt->condition) {
                std::cout << indentStr << "  Condition:" << std::endl;
                printAST(stmt->condition.get(), indent + 2);
            }
            if (stmt->increment) {
                std::cout << indentStr << "  Increment:" << std::endl;
                printAST(stmt->increment.get(), indent + 2);
            }
            std::cout << indentStr << "  Body:" << std::endl;
            printAST(stmt->body.get(), indent + 2);
        }
        else if (auto* stmt = dynamic_cast<const Compiler::ReturnStmt*>(node)) {
            std::cout << indentStr << "Return" << std::endl;
            if (stmt->value) {
                printAST(stmt->value.get(), indent + 1);
            }
        }
        else if (auto* stmt = dynamic_cast<const Compiler::ExprStmt*>(node)) {
            std::cout << indentStr << "ExprStmt" << std::endl;
            printAST(stmt->expression.get(), indent + 1);
        }
        // Print declarations
        else if (auto* decl = dynamic_cast<const Compiler::FunctionDecl*>(node)) {
            std::cout << indentStr << "Function(" << getTypeName(decl->returnType->baseType)
                      << (decl->returnType->isArray() ? "[]" : "") << " " << decl->name << ")" << std::endl;
            std::cout << indentStr << "  Params[" << decl->parameters.size() << "]:";
            for (const auto& param : decl->parameters) {
                std::cout << " " << getTypeName(param->type->baseType)
                          << (param->type->isArray() ? "[]" : "") << " " << param->name;
            }
            std::cout << std::endl;
            std::cout << indentStr << "  Body:" << std::endl;
            printAST(decl->body.get(), indent + 2);
        }
        else if (auto* prog = dynamic_cast<const Compiler::Program*>(node)) {
            std::cout << indentStr << "Program" << std::endl;
            std::cout << indentStr << "  Functions[" << prog->functions.size() << "]:";
            for (const auto& func : prog->functions) {
                std::cout << " " << func->name;
            }
            std::cout << std::endl;
            for (const auto& func : prog->functions) {
                printAST(func.get(), indent + 1);
            }
            std::cout << indentStr << "  Statements[" << prog->statements.size() << "]:" << std::endl;
            for (const auto& stmt : prog->statements) {
                printAST(stmt.get(), indent + 1);
            }
        }
        else {
            std::cout << indentStr << "Unknown AST node" << std::endl;
        }
    }
} // namespace Compiler

int main(int argc, char *argv[]) {
    if (argc < 2) {
        std::cout << "Usage: ./comp <path_to_file.txt>" << std::endl;
        return 1;
    }

    std::string sourceCode = Compiler::loadSource(argv[1]);

    // Debugging tokenizer
    Compiler::tokenizeAndPrint(sourceCode);

    // Parse the source code
    std::cout << "\n--- Parsing ---" << std::endl;
    try {
        // Lexical and syntactic analysis
        Compiler::Tokenizer parserTokenizer(sourceCode.c_str());
        Compiler::Parser parser(parserTokenizer);
        std::unique_ptr<Compiler::Program> program = parser.parse();

        // Debugging AST Tree
        std::cout << "\n--- AST Tree ---" << std::endl;
        Compiler::printAST(program.get());
        std::cout << "\nParsing completed successfully!" << std::endl;

        // Semantic analysis
        std::cout << "\n--- Semantic analysis ---" << std::endl;
        Compiler::SemanticAnalyzer semanticAnalyzer;
        semanticAnalyzer.analyze(program.get());
        std::cout << "Semantic analysis completed successfully!" << std::endl;

        // Generator
        std::cout << "\n--- Code generation ---" << std::endl;
        Compiler::Generator generator;
        generator.generate(program.get());
        std::cout << "Code generation completed successfully!" << std::endl;

    } catch (const std::exception &e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}