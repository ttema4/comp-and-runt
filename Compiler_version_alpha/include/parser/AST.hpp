#pragma once

#include <string>
#include <vector>
#include <memory>
#include "tokenizer/Token.hpp"

namespace Compiler {
    /**
     * Base class for all AST (Abstract Syntax Tree) nodes.
     * Provides a common interface for all syntax tree nodes.
     */
    class ASTNode {
    public:
        virtual ~ASTNode() = default;

        int line; // Line number where this node appears in source code

        ASTNode(int lineNum) : line(lineNum) {
        }
    };

    // Forward declarations
    class Expression;
    class Statement;
    class Type;

    /**
     * Represents a type in the language.
     * Can be a primitive type (int, long, bool, void) or an array type.
     *
     * Methods:
     * - isArray(): Returns true if this is an array type
     * - getBaseType(): Returns the base type (int, long, bool, void)
     * - isVoid(): Returns true if type is void
     */
    class Type : public ASTNode {
    public:
        TokenType baseType; // KW_INT, KW_LONG, KW_BOOL, KW_VOID
        bool isArrayType; // true if this is an array type (e.g., int[])

        Type(int lineNum, TokenType base, bool isArray = false)
            : ASTNode(lineNum), baseType(base), isArrayType(isArray) {
        }

        bool isArray() const { return isArrayType; }
        TokenType getBaseType() const { return baseType; }
        bool isVoid() const { return baseType == KW_VOID; }
    };

    /**
     * Represents a function parameter declaration.
     * Contains the parameter type and name.
     *
     * Fields:
     * - type: The type of the parameter
     * - name: The parameter name (identifier)
     */
    class Parameter : public ASTNode {
    public:
        std::unique_ptr<Type> type;
        std::string name;

        Parameter(int lineNum, std::unique_ptr<Type> paramType, const std::string &paramName)
            : ASTNode(lineNum), type(std::move(paramType)), name(paramName) {
        }
    };

    // ==================== EXPRESSIONS ====================

    /**
     * Base class for all expression nodes.
     * Expressions evaluate to a value.
     */
    class Expression : public ASTNode {
    public:
        Expression(int lineNum) : ASTNode(lineNum) {
        }
    };

    /**
     * Represents an integer literal expression (e.g., 42, 100).
     *
     * Fields:
     * - value: The integer value (stored as long long)
     */
    class IntLiteralExpr : public Expression {
    public:
        long long value;

        IntLiteralExpr(int lineNum, long long val)
            : Expression(lineNum), value(val) {
        }
    };

    /**
     * Represents a boolean literal expression (true or false).
     *
     * Fields:
     * - value: The boolean value (true = 1, false = 0)
     */
    class BoolLiteralExpr : public Expression {
    public:
        bool value;

        BoolLiteralExpr(int lineNum, bool val)
            : Expression(lineNum), value(val) {
        }
    };

    /**
     * Represents a variable reference expression (e.g., x, myVar).
     *
     * Fields:
     * - name: The variable name
     */
    class VarExpr : public Expression {
    public:
        std::string name;

        VarExpr(int lineNum, const std::string &varName)
            : Expression(lineNum), name(varName) {
        }
    };

    /**
     * Represents a binary operation expression (e.g., a + b, x < y).
     *
     * Fields:
     * - op: The operator token type (OP_PLUS, OP_MINUS, CMP_EQ, etc.)
     * - left: The left operand expression
     * - right: The right operand expression
     */
    class BinaryExpr : public Expression {
    public:
        TokenType op;
        std::unique_ptr<Expression> left;
        std::unique_ptr<Expression> right;

        BinaryExpr(int lineNum, TokenType opType,
                   std::unique_ptr<Expression> leftExpr,
                   std::unique_ptr<Expression> rightExpr)
            : Expression(lineNum), op(opType),
              left(std::move(leftExpr)), right(std::move(rightExpr)) {
        }
    };

    /**
     * Represents a unary operation expression (e.g., -x, !flag).
     *
     * Fields:
     * - op: The operator token type (OP_MINUS for negation)
     * - operand: The operand expression
     */
    class UnaryExpr : public Expression {
    public:
        TokenType op;
        std::unique_ptr<Expression> operand;

        UnaryExpr(int lineNum, TokenType opType, std::unique_ptr<Expression> expr)
            : Expression(lineNum), op(opType), operand(std::move(expr)) {
        }
    };

    /**
     * Represents a function call expression (e.g., factorial(3), print(x)).
     *
     * Fields:
     * - name: The function name
     * - arguments: Vector of argument expressions
     */
    class CallExpr : public Expression {
    public:
        std::string name;
        std::vector<std::unique_ptr<Expression> > arguments;

        CallExpr(int lineNum, const std::string &funcName)
            : Expression(lineNum), name(funcName) {
        }
    };

    /**
     * Represents an array access expression (e.g., arr[i], A[0]).
     *
     * Fields:
     * - array: The array expression (usually a variable)
     * - index: The index expression
     */
    class ArrayAccessExpr : public Expression {
    public:
        std::unique_ptr<Expression> array;
        std::unique_ptr<Expression> index;

        ArrayAccessExpr(int lineNum, std::unique_ptr<Expression> arrExpr,
                        std::unique_ptr<Expression> idxExpr)
            : Expression(lineNum), array(std::move(arrExpr)), index(std::move(idxExpr)) {
        }
    };

    /**
     * Represents an array literal expression (e.g., [1, 2, 3]).
     *
     * Fields:
     * - elements: Vector of element expressions
     */
    class ArrayLiteralExpr : public Expression {
    public:
        std::vector<std::unique_ptr<Expression> > elements;

        ArrayLiteralExpr(int lineNum) : Expression(lineNum) {
        }
    };

    /**
     * Represents a new array allocation expression (e.g., new int[10]).
     *
     * Fields:
     * - elementType: The type of array elements
     * - size: The size expression
     */
    class NewArrayExpr : public Expression {
    public:
        std::unique_ptr<Type> elementType;
        std::unique_ptr<Expression> size;

        NewArrayExpr(int lineNum, std::unique_ptr<Type> elemType,
                     std::unique_ptr<Expression> sizeExpr)
            : Expression(lineNum), elementType(std::move(elemType)), size(std::move(sizeExpr)) {
        }
    };

    /**
     * Represents an assignment expression (e.g., x = 5, arr[i] = value).
     *
     * Fields:
     * - target: The left-hand side (variable or array access)
     * - value: The right-hand side expression
     */
    class AssignExpr : public Expression {
    public:
        std::unique_ptr<Expression> target;
        std::unique_ptr<Expression> value;

        AssignExpr(int lineNum, std::unique_ptr<Expression> targetExpr,
                   std::unique_ptr<Expression> valueExpr)
            : Expression(lineNum), target(std::move(targetExpr)), value(std::move(valueExpr)) {
        }
    };

    // ==================== STATEMENTS ====================

    /**
     * Base class for all statement nodes.
     * Statements perform actions but don't necessarily return values.
     */
    class Statement : public ASTNode {
    public:
        Statement(int lineNum) : ASTNode(lineNum) {
        }
    };

    /**
     * Represents a block statement (e.g., { stmt1; stmt2; }).
     *
     * Fields:
     * - statements: Vector of statements in the block
     */
    class BlockStmt : public Statement {
    public:
        std::vector<std::unique_ptr<Statement> > statements;

        BlockStmt(int lineNum) : Statement(lineNum) {
        }
    };

    /**
     * Represents a variable declaration statement (e.g., int x = 5;).
     *
     * Fields:
     * - type: The variable type
     * - name: The variable name
     * - initializer: Optional initializer expression (nullptr if not initialized)
     */
    class VarDeclStmt : public Statement {
    public:
        std::unique_ptr<Type> type;
        std::string name;
        std::unique_ptr<Expression> initializer;

        VarDeclStmt(int lineNum, std::unique_ptr<Type> varType, const std::string &varName)
            : Statement(lineNum), type(std::move(varType)), name(varName), initializer(nullptr) {
        }
    };

    /**
     * Represents an if statement (e.g., if (condition) { ... } else { ... }).
     *
     * Fields:
     * - condition: The condition expression
     * - thenBranch: The statement to execute if condition is true
     * - elseBranch: Optional else branch (nullptr if no else clause)
     */
    class IfStmt : public Statement {
    public:
        std::unique_ptr<Expression> condition;
        std::unique_ptr<Statement> thenBranch;
        std::unique_ptr<Statement> elseBranch;

        IfStmt(int lineNum, std::unique_ptr<Expression> cond,
               std::unique_ptr<Statement> thenStmt)
            : Statement(lineNum), condition(std::move(cond)),
              thenBranch(std::move(thenStmt)), elseBranch(nullptr) {
        }
    };

    /**
     * Represents a while loop statement (e.g., while (condition) { ... }).
     *
     * Fields:
     * - condition: The loop condition expression
     * - body: The loop body statement
     */
    class WhileStmt : public Statement {
    public:
        std::unique_ptr<Expression> condition;
        std::unique_ptr<Statement> body;

        WhileStmt(int lineNum, std::unique_ptr<Expression> cond,
                  std::unique_ptr<Statement> bodyStmt)
            : Statement(lineNum), condition(std::move(cond)), body(std::move(bodyStmt)) {
        }
    };

    /**
     * Represents a for loop statement (e.g., for (int i = 0; i < n; i = i + 1) { ... }).
     *
     * Fields:
     * - init: Optional initialization statement (usually variable declaration)
     * - condition: The loop condition expression
     * - increment: Optional increment expression (usually assignment)
     * - body: The loop body statement
     */
    class ForStmt : public Statement {
    public:
        std::unique_ptr<Statement> init;
        std::unique_ptr<Expression> condition;
        std::unique_ptr<Expression> increment;
        std::unique_ptr<Statement> body;

        ForStmt(int lineNum, std::unique_ptr<Statement> initStmt,
                std::unique_ptr<Expression> cond,
                std::unique_ptr<Expression> incr,
                std::unique_ptr<Statement> bodyStmt)
            : Statement(lineNum), init(std::move(initStmt)), condition(std::move(cond)),
              increment(std::move(incr)), body(std::move(bodyStmt)) {
        }
    };

    /**
     * Represents a return statement (e.g., return 5; or return;).
     *
     * Fields:
     * - value: Optional return value expression (nullptr if void return)
     */
    class ReturnStmt : public Statement {
    public:
        std::unique_ptr<Expression> value;

        ReturnStmt(int lineNum, std::unique_ptr<Expression> returnValue = nullptr)
            : Statement(lineNum), value(std::move(returnValue)) {
        }
    };

    /**
     * Represents an expression statement (e.g., print(x);, x = 5;).
     * Used when an expression is used as a statement (function calls, assignments).
     *
     * Fields:
     * - expression: The expression to evaluate
     */
    class ExprStmt : public Statement {
    public:
        std::unique_ptr<Expression> expression;

        ExprStmt(int lineNum, std::unique_ptr<Expression> expr)
            : Statement(lineNum), expression(std::move(expr)) {
        }
    };

    // ==================== DECLARATIONS ====================

    /**
     * Represents a function declaration (e.g., int factorial(int n) { ... }).
     *
     * Fields:
     * - returnType: The function return type
     * - name: The function name
     * - parameters: Vector of function parameters
     * - body: The function body (block statement)
     */
    class FunctionDecl : public ASTNode {
    public:
        std::unique_ptr<Type> returnType;
        std::string name;
        std::vector<std::unique_ptr<Parameter> > parameters;
        std::unique_ptr<BlockStmt> body;

        FunctionDecl(int lineNum, std::unique_ptr<Type> retType, const std::string &funcName)
            : ASTNode(lineNum), returnType(std::move(retType)), name(funcName) {
        }
    };

    /**
     * Represents the entire program (root of AST).
     * Contains all function declarations and top-level statements.
     *
     * Fields:
     * - functions: Vector of function declarations
     * - statements: Vector of top-level statements (executed in order)
     */
    class Program : public ASTNode {
    public:
        std::vector<std::unique_ptr<FunctionDecl> > functions;
        std::vector<std::unique_ptr<Statement> > statements;

        Program() : ASTNode(0) {
        }
    };
} // namespace Compiler
