#pragma once

#include "AST.hpp"
#include "tokenizer/Tokenizer.hpp"
#include <vector>
#include <memory>

namespace Compiler {
    /**
     * Recursive descent parser for the language.
     *
     * The parser builds an Abstract Syntax Tree (AST) from a sequence of tokens
     * provided by the Tokenizer. It implements a recursive descent parsing algorithm
     * following the language grammar rules.
     *
     * Grammar Overview:
     *   Program -> Function* Statement*
     *   Function -> Type IDENTIFIER (Params) { Statement* }
     *   Statement -> VarDecl | IfStmt | WhileStmt | ForStmt | ReturnStmt | ExprStmt | Block
     *   Expression -> Assignment
     *   Assignment -> LogicalOr (= Assignment)?
     *   LogicalOr -> LogicalAnd (|| LogicalAnd)*
     *   LogicalAnd -> Equality (&& Equality)*
     *   Equality -> Comparison ((==|!=) Comparison)*
     *   Comparison -> Additive ((<|>|<=|>=) Additive)*
     *   Additive -> Multiplicative ((+|-) Multiplicative)*
     *   Multiplicative -> Unary ((*|/|%) Unary)*
     *   Unary -> (-|!) Unary | Postfix
     *   Postfix -> Primary ([] | ())*
     *   Primary -> IDENTIFIER | INT_LITERAL | BOOL_LITERAL | (Expression) | ArrayLiteral | NewArray
     *
     * Methods:
     *   - parse(): Main entry point, parses entire program
     *   - parseFunction(): Parses a function declaration
     *   - parseStatement(): Parses a single statement
     *   - parseExpression(): Parses an expression (with precedence handling)
     *   - parseType(): Parses a type specification
     *   - parseArrayLiteral(): Parses an array literal [a, b, c]
     *   - parseNewArray(): Parses new type[size] expression
     *   - parseCallOrVar(): Parses function call or variable reference
     *   - parsePostfix(): Parses postfix operations (array access, function calls)
     *   - parsePrimary(): Parses primary expressions (literals, identifiers, parentheses)
     *   - parseBlock(): Parses a block statement { ... }
     *   - parseIfStatement(): Parses if-else statement
     *   - parseWhileStatement(): Parses while loop
     *   - parseForStatement(): Parses for loop
     *   - parseReturnStatement(): Parses return statement
     *   - parseVarDeclaration(): Parses variable declaration
     *   - advance(): Advances to next token
     *   - peek(): Returns current token without consuming
     *   - expect(): Checks if current token matches expected type, advances if match
     *   - isAtEnd(): Checks if parser reached end of tokens
     */
    class Parser {
    private:
        std::vector<Token> tokens;
        size_t current;

        /**
         * Advances to the next token and returns the previous one.
         * Returns the token that was consumed.
         */
        Token advance();

        /**
         * Returns the current token without consuming it.
         * Returns TOKEN_EOF if at end of tokens.
         */
        Token peek() const;

        /**
         * Returns the token at offset positions ahead without consuming.
         * peek(0) is equivalent to peek().
         */
        Token peek(int offset) const;

        /**
         * Checks if current token type matches the expected type.
         * If match, advances and returns true. Otherwise returns false.
         */
        bool match(TokenType type);

        /**
         * Checks if current token type matches any of the given types.
         * If match, advances and returns true. Otherwise returns false.
         */
        bool matchAny(const std::vector<TokenType> &types);

        /**
         * Checks if current token type matches the expected type.
         * If match, advances. Otherwise throws parse error.
         */
        Token expect(TokenType type, const std::string &errorMessage);

        /**
         * Checks if parser has reached the end of tokens.
         */
        bool isAtEnd() const;

        /**
         * Throws a parse error with message at current token's line.
         */
        void error(const std::string &message);

        // Expression parsing methods (ordered by precedence, lowest to highest)

        /**
         * Main entry point for parsing expressions.
         * Delegates to parseAssignment() which handles the full expression grammar.
         */
        std::unique_ptr<Expression> parseExpression();

        /**
         * Parses an assignment expression.
         * Assignment has right associativity: a = b = c means a = (b = c)
         */
        std::unique_ptr<Expression> parseAssignment();

        /**
         * Parses a logical OR expression (||).
         * Left associative: a || b || c means ((a || b) || c)
         */
        std::unique_ptr<Expression> parseLogicalOr();

        /**
         * Parses a logical AND expression (&&).
         * Left associative: a && b && c means ((a && b) && c)
         */
        std::unique_ptr<Expression> parseLogicalAnd();

        /**
         * Parses equality expressions (==, !=).
         * Left associative: a == b != c means ((a == b) != c)
         */
        std::unique_ptr<Expression> parseEquality();

        /**
         * Parses comparison expressions (<, >, <=, >=).
         * Left associative: a < b <= c means ((a < b) <= c)
         */
        std::unique_ptr<Expression> parseComparison();

        /**
         * Parses additive expressions (+, -).
         * Left associative: a + b - c means ((a + b) - c)
         */
        std::unique_ptr<Expression> parseAdditive();

        /**
         * Parses multiplicative expressions (*, /, %).
         * Left associative: a * b / c means ((a * b) / c)
         */
        std::unique_ptr<Expression> parseMultiplicative();

        /**
         * Parses unary expressions.
         */
        std::unique_ptr<Expression> parseUnary();

        /**
         * Parses postfix expressions (array access, function calls).
         * Left associative: arr[i][j] means (arr[i])[j]
         */
        std::unique_ptr<Expression> parsePostfix();

        /**
         * Parses primary expressions (literals, identifiers, parentheses, array literals, new arrays).
         */
        std::unique_ptr<Expression> parsePrimary();

        /**
         * Parses an array literal expression [elem1, elem2, ...].
         */
        std::unique_ptr<ArrayLiteralExpr> parseArrayLiteral();

        /**
         * Parses a new array expression new type[size].
         */
        std::unique_ptr<NewArrayExpr> parseNewArray();

        /**
         * Parses a type specification (int, long, bool, void, or array types).
         */
        std::unique_ptr<Type> parseType();

        /**
        * Parses a type specification (int, long, bool, void, or array types).
        */
        std::unique_ptr<Type> parseArrayType();

        /**
         * Parses a block statement { statements... }.
         */
        std::unique_ptr<BlockStmt> parseBlock();

        /**
         * Parses a single statement.
         */
        std::unique_ptr<Statement> parseStatement();

        /**
         * Parses an if-else statement.
         */
        std::unique_ptr<IfStmt> parseIfStatement();

        /**
         * Parses a while loop statement.
         */
        std::unique_ptr<WhileStmt> parseWhileStatement();

        /**
         * Parses a for loop statement.
         */
        std::unique_ptr<ForStmt> parseForStatement();

        /**
         * Parses a return statement.
         */
        std::unique_ptr<ReturnStmt> parseReturnStatement();

        /**
         * Parses a variable declaration statement.
         */
        std::unique_ptr<VarDeclStmt> parseVarDeclaration();

        /**
         * Parses a function declaration.
         */
        std::unique_ptr<FunctionDecl> parseFunction();

    public:
        /**
         * Constructs a parser with a tokenizer.
         * Collects all tokens from the tokenizer into a vector.
         */
        Parser(Tokenizer &tokenizer);

        /**
         * Main parsing entry point.
         * Parses the entire program and returns the root AST node.
         */
        std::unique_ptr<Program> parse();
    };
} // namespace Compiler
