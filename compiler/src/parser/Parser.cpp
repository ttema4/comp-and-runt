#include "parser/Parser.hpp"
#include <stdexcept>
#include <sstream>

namespace Compiler {
    Parser::Parser(Tokenizer &tokenizer) : current(0) {
        // Collect all tokens from the tokenizer
        Token token;
        do {
            token = tokenizer.next();
            tokens.push_back(token);
        } while (token.type != TOKEN_EOF);
    }

    Token Parser::advance() {
        if (!isAtEnd()) {
            current++;
        }
        return tokens[current - 1];
    }

    Token Parser::peek() const {
        return peek(0);
    }

    Token Parser::peek(int offset) const {
        if (current + offset >= tokens.size()) {
            return tokens.back(); // Return EOF token
        }
        return tokens[current + offset];
    }

    bool Parser::match(TokenType type) {
        if (isAtEnd()) return false;
        if (peek().type == type) {
            advance();
            return true;
        }
        return false;
    }

    bool Parser::matchAny(const std::vector<TokenType> &types) {
        for (TokenType type: types) {
            if (match(type)) {
                return true;
            }
        }
        return false;
    }

    Token Parser::expect(TokenType type, const std::string &errorMessage) {
        if (peek().type == type) {
            return advance();
        }
        error(errorMessage);
        return Token(); // Never reached, but satisfies return type
    }

    bool Parser::isAtEnd() const {
        return peek().type == TOKEN_EOF;
    }

    void Parser::error(const std::string &message) {
        int line = isAtEnd() ? tokens.back().line : peek().line;
        std::ostringstream oss;
        oss << "[Parse Error] Line " << line << ": " << message;
        throw std::runtime_error(oss.str());
    }

    // ==================== TYPE PARSING ====================

    std::unique_ptr<Type> Parser::parseType() {
        Token typeToken = peek();
        TokenType baseType;

        // Parse base type keyword
        if (match(KW_INT)) {
            baseType = KW_INT;
        } else if (match(KW_LONG)) {
            baseType = KW_LONG;
        } else if (match(KW_BOOL)) {
            baseType = KW_BOOL;
        } else if (match(KW_VOID)) {
            baseType = KW_VOID;
        } else {
            error("Expected type (int, long, bool, or void)");
            return nullptr;
        }

        // Check for array type []
        bool isArray = false;
        if (match(LBRACKET)) {
            expect(RBRACKET, "Expected ']' after array type");
            isArray = true;
        }

        return std::make_unique<Type>(typeToken.line, baseType, isArray);
    }

    std::unique_ptr<Type> Parser::parseArrayType() {
        Token typeToken = peek();
        TokenType baseType;

        // Parse base type keyword
        if (match(KW_INT)) {
            baseType = KW_INT;
        } else if (match(KW_LONG)) {
            baseType = KW_LONG;
        } else if (match(KW_BOOL)) {
            baseType = KW_BOOL;
        } else if (match(KW_VOID)) {
            baseType = KW_VOID;
        } else {
            error("Expected type (int, long, bool, or void)");
            return nullptr;
        }

        bool isArray = false;
        if (match(LBRACKET)) {
            isArray = true;
        }

        return std::make_unique<Type>(typeToken.line, baseType, isArray);
    }

    // ==================== EXPRESSION PARSING ====================

    std::unique_ptr<Expression> Parser::parseExpression() {
        return parseAssignment();
    }

    std::unique_ptr<Expression> Parser::parseAssignment() {
        // Parse left-hand side (can be variable or array access)
        std::unique_ptr<Expression> expr = parseLogicalOr();

        // Check for assignment operator
        if (match(OP_ASSIGN)) {
            Token opToken = tokens[current - 1];
            // Right associativity: a = b = c means a = (b = c)
            std::unique_ptr<Expression> value = parseAssignment();

            // Create assignment expression
            // Target can be variable or array access
            return std::make_unique<AssignExpr>(opToken.line, std::move(expr), std::move(value));
        }

        return expr;
    }

    std::unique_ptr<Expression> Parser::parseLogicalOr() {
        std::unique_ptr<Expression> expr = parseLogicalAnd();

        // Left associativity: a || b || c means ((a || b) || c)
        while (true) {
            if (match(OP_LOR)) {
                Token opToken = tokens[current - 1];
                std::unique_ptr<Expression> right = parseLogicalAnd();
                expr = std::make_unique<BinaryExpr>(opToken.line, opToken.type,
                                                    std::move(expr), std::move(right));
            } else {
                break;
            }
        }

        return expr;
    }

    std::unique_ptr<Expression> Parser::parseLogicalAnd() {
        std::unique_ptr<Expression> expr = parseEquality();

        // Left associativity: a && b && c means ((a && b) && c)
        while (true) {
            if (match(OP_LAND)) {
                Token opToken = tokens[current - 1];
                std::unique_ptr<Expression> right = parseEquality();
                expr = std::make_unique<BinaryExpr>(opToken.line, opToken.type,
                                                    std::move(expr), std::move(right));
            } else {
                break;
            }
        }

        return expr;
    }

    std::unique_ptr<Expression> Parser::parseEquality() {
        std::unique_ptr<Expression> expr = parseComparison();

        // Left associativity: a == b != c means ((a == b) != c)
        while (true) {
            Token opToken;
            if (match(OP_EQ)) {
                opToken = tokens[current - 1];
            } else if (match(OP_NE)) {
                opToken = tokens[current - 1];
            } else {
                break;
            }

            std::unique_ptr<Expression> right = parseComparison();
            expr = std::make_unique<BinaryExpr>(opToken.line, opToken.type,
                                                std::move(expr), std::move(right));
        }

        return expr;
    }

    std::unique_ptr<Expression> Parser::parseComparison() {
        std::unique_ptr<Expression> expr = parseAdditive();

        // Left associativity: a < b <= c means ((a < b) <= c)
        while (true) {
            Token opToken;
            if (match(OP_LT)) {
                opToken = tokens[current - 1];
            } else if (match(OP_GT)) {
                opToken = tokens[current - 1];
            } else if (match(OP_LE)) {
                opToken = tokens[current - 1];
            } else if (match(OP_GE)) {
                opToken = tokens[current - 1];
            } else {
                break;
            }

            std::unique_ptr<Expression> right = parseAdditive();
            expr = std::make_unique<BinaryExpr>(opToken.line, opToken.type,
                                                std::move(expr), std::move(right));
        }

        return expr;
    }

    std::unique_ptr<Expression> Parser::parseAdditive() {
        std::unique_ptr<Expression> expr = parseMultiplicative();

        // Left associativity: a + b - c means ((a + b) - c)
        while (true) {
            Token opToken;
            if (match(OP_PLUS)) {
                opToken = tokens[current - 1];
            } else if (match(OP_MINUS)) {
                opToken = tokens[current - 1];
            } else {
                break;
            }

            std::unique_ptr<Expression> right = parseMultiplicative();
            expr = std::make_unique<BinaryExpr>(opToken.line, opToken.type,
                                                std::move(expr), std::move(right));
        }

        return expr;
    }

    std::unique_ptr<Expression> Parser::parseMultiplicative() {
        std::unique_ptr<Expression> expr = parseUnary();

        // Left associativity: a * b / c means ((a * b) / c)
        while (true) {
            Token opToken;
            if (match(OP_MUL)) {
                opToken = tokens[current - 1];
            } else if (match(OP_DIV)) {
                opToken = tokens[current - 1];
            } else if (match(OP_MOD)) {
                opToken = tokens[current - 1];
            } else {
                break;
            }

            std::unique_ptr<Expression> right = parseUnary();
            expr = std::make_unique<BinaryExpr>(opToken.line, opToken.type,
                                                std::move(expr), std::move(right));
        }

        return expr;
    }

    std::unique_ptr<Expression> Parser::parseUnary() {
        // Right associativity: - -x means -(-x)
        Token opToken;
        if (match(OP_MINUS)) {
            opToken = tokens[current - 1];
            std::unique_ptr<Expression> operand = parseUnary();
            return std::make_unique<UnaryExpr>(opToken.line, OP_MINUS, std::move(operand));
        }

        return parsePostfix();
    }

    std::unique_ptr<Expression> Parser::parsePostfix() {
        std::unique_ptr<Expression> expr = parsePrimary();

        // Left associativity: arr[i][j] means (arr[i])[j]
        // Also handles function calls: func()()
        while (true) {
            if (match(LBRACKET)) {
                // Array access: expr[index]
                Token bracketToken = tokens[current - 1];
                std::unique_ptr<Expression> index = parseExpression();
                expect(RBRACKET, "Expected ']' after array index");
                expr = std::make_unique<ArrayAccessExpr>(bracketToken.line,
                                                         std::move(expr), std::move(index));
            } else if (match(LPAREN)) {
                // Function call: expr(args)
                Token parenToken = tokens[current - 1];

                // Try to get function name from expr if it's a variable
                std::string funcName;
                if (auto *varExpr = dynamic_cast<VarExpr *>(expr.get())) {
                    funcName = varExpr->name;
                } else {
                    error("Function call must be on identifier");
                }

                // Parse call arguments (already consumed '(')
                auto callExpr = std::make_unique<CallExpr>(parenToken.line, funcName);

                // Check for empty argument list
                if (!match(RPAREN)) {
                    // Parse first argument
                    callExpr->arguments.push_back(parseExpression());

                    // Parse remaining arguments separated by commas
                    while (match(COMMA)) {
                        callExpr->arguments.push_back(parseExpression());
                    }

                    expect(RPAREN, "Expected ')' after function arguments");
                }

                expr = std::move(callExpr);
            } else {
                break;
            }
        }

        return expr;
    }

    std::unique_ptr<Expression> Parser::parsePrimary() {
        Token token = peek();

        // Integer literal
        if (match(TOKEN_INT_LITERAL)) {
            return std::make_unique<IntLiteralExpr>(token.line, token.intValue);
        }

        // Boolean literals
        if (match(KW_TRUE)) {
            return std::make_unique<BoolLiteralExpr>(token.line, true);
        }
        if (match(KW_FALSE)) {
            return std::make_unique<BoolLiteralExpr>(token.line, false);
        }

        // Parenthesized expression
        if (match(LPAREN)) {
            std::unique_ptr<Expression> expr = parseExpression();
            expect(RPAREN, "Expected ')' after expression");
            return expr;
        }

        // Array literal [elem1, elem2, ...]
        if (match(LBRACKET)) {
            return parseArrayLiteral();
        }

        // New array: new type[size]
        if (match(KW_NEW)) {
            return parseNewArray();
        }

        // Identifier (variable or function name)
        // Note: Function calls are handled in parsePostfix after seeing '('
        if (match(TOKEN_IDENTIFIER)) {
            std::string name = token.text;
            return std::make_unique<VarExpr>(token.line, name);
        }

        error("Expected expression");
        return nullptr;
    }

    std::unique_ptr<ArrayLiteralExpr> Parser::parseArrayLiteral() {
        Token bracketToken = tokens[current - 1];
        auto arrayExpr = std::make_unique<ArrayLiteralExpr>(bracketToken.line);

        // Check for empty array []
        if (match(RBRACKET)) {
            return arrayExpr;
        }

        // Parse first element
        arrayExpr->elements.push_back(parseExpression());

        // Parse remaining elements separated by commas
        while (match(COMMA)) {
            arrayExpr->elements.push_back(parseExpression());
        }

        expect(RBRACKET, "Expected ']' after array literal");
        return arrayExpr;
    }

    std::unique_ptr<NewArrayExpr> Parser::parseNewArray() {
        Token newToken = tokens[current - 1];

        // Parse element type
        std::unique_ptr<Type> elementType = parseArrayType();

        // Parse size expression in brackets
        std::unique_ptr<Expression> size = parseExpression();
        expect(RBRACKET, "Expected ']' after size in new array expression");

        return std::make_unique<NewArrayExpr>(newToken.line,
                                              std::move(elementType), std::move(size));
    }

    // ==================== STATEMENT PARSING ====================

    std::unique_ptr<BlockStmt> Parser::parseBlock() {
        Token braceToken = peek();
        expect(LBRACE, "Expected '{' to start block");

        auto block = std::make_unique<BlockStmt>(braceToken.line);

        // Parse statements until closing brace
        while (!match(RBRACE)) {
            if (isAtEnd()) {
                error("Expected '}' to close block");
                break;
            }
            block->statements.push_back(parseStatement());
        }

        return block;
    }

    std::unique_ptr<Statement> Parser::parseStatement() {
        Token token = peek();

        // Variable declaration
        if (token.type == KW_INT || token.type == KW_LONG ||
            token.type == KW_BOOL) {
            return parseVarDeclaration();
        }

        // If statement
        if (match(KW_IF)) {
            return parseIfStatement();
        }

        // While statement
        if (match(KW_WHILE)) {
            return parseWhileStatement();
        }

        // For statement
        if (match(KW_FOR)) {
            return parseForStatement();
        }

        // Return statement
        if (match(KW_RETURN)) {
            return parseReturnStatement();
        }

        // Block statement
        if (match(LBRACE)) {
            current--; // Put back the token
            return parseBlock();
        }

        // Expression statement (function call, assignment, etc.)
        std::unique_ptr<Expression> expr = parseExpression();
        expect(SEMICOLON, "Expected ';' after statement");
        return std::make_unique<ExprStmt>(token.line, std::move(expr));
    }

    std::unique_ptr<IfStmt> Parser::parseIfStatement() {
        Token ifToken = tokens[current - 1];

        expect(LPAREN, "Expected '(' after 'if'");
        std::unique_ptr<Expression> condition = parseExpression();
        expect(RPAREN, "Expected ')' after if condition");

        std::unique_ptr<Statement> thenBranch = parseStatement();

        // Optional else clause
        std::unique_ptr<Statement> elseBranch = nullptr;
        if (match(KW_ELSE)) {
            elseBranch = parseStatement();
        }

        auto ifStmt = std::make_unique<IfStmt>(ifToken.line, std::move(condition),
                                               std::move(thenBranch));
        ifStmt->elseBranch = std::move(elseBranch);
        return ifStmt;
    }

    std::unique_ptr<WhileStmt> Parser::parseWhileStatement() {
        Token whileToken = tokens[current - 1];

        expect(LPAREN, "Expected '(' after 'while'");
        std::unique_ptr<Expression> condition = parseExpression();
        expect(RPAREN, "Expected ')' after while condition");

        std::unique_ptr<Statement> body = parseStatement();

        return std::make_unique<WhileStmt>(whileToken.line, std::move(condition),
                                           std::move(body));
    }

    std::unique_ptr<ForStmt> Parser::parseForStatement() {
        Token forToken = tokens[current - 1];

        expect(LPAREN, "Expected '(' after 'for'");

        // Parse initialization (optional)
        std::unique_ptr<Statement> init = nullptr;
        if (!match(SEMICOLON)) {
            // Check if it's a variable declaration
            Token token = peek();
            if (token.type == KW_INT || token.type == KW_LONG || token.type == KW_BOOL) {
                init = parseVarDeclaration();
            } else {
                // Expression statement
                std::unique_ptr<Expression> expr = parseExpression();
                expect(SEMICOLON, "Expected ';' after for loop initialization");
                init = std::make_unique<ExprStmt>(token.line, std::move(expr));
            }
        }

        // Parse condition (optional)
        std::unique_ptr<Expression> condition = nullptr;
        if (!match(SEMICOLON)) {
            condition = parseExpression();
            expect(SEMICOLON, "Expected ';' after for loop condition");
        }

        // Parse increment (optional)
        std::unique_ptr<Expression> increment = nullptr;
        if (!match(RPAREN)) {
            increment = parseExpression();
            expect(RPAREN, "Expected ')' after for loop increment");
        }

        // Parse body
        std::unique_ptr<Statement> body = parseStatement();

        return std::make_unique<ForStmt>(forToken.line, std::move(init),
                                         std::move(condition), std::move(increment),
                                         std::move(body));
    }

    std::unique_ptr<ReturnStmt> Parser::parseReturnStatement() {
        Token returnToken = tokens[current - 1];

        // Check for return value
        std::unique_ptr<Expression> value = nullptr;
        if (peek().type != SEMICOLON) {
            value = parseExpression();
        }

        expect(SEMICOLON, "Expected ';' after return statement");
        return std::make_unique<ReturnStmt>(returnToken.line, std::move(value));
    }

    std::unique_ptr<VarDeclStmt> Parser::parseVarDeclaration() {
        Token typeToken = peek();
        std::unique_ptr<Type> type = parseType();

        expect(TOKEN_IDENTIFIER, "Expected variable name after type");
        Token nameToken = tokens[current - 1];
        std::string name = nameToken.text;

        auto varDecl = std::make_unique<VarDeclStmt>(typeToken.line, std::move(type), name);

        // Optional initializer
        if (match(OP_ASSIGN)) {
            varDecl->initializer = parseExpression();
        }

        expect(SEMICOLON, "Expected ';' after variable declaration");
        return varDecl;
    }

    // ==================== FUNCTION AND PROGRAM PARSING ====================

    std::unique_ptr<FunctionDecl> Parser::parseFunction() {
        Token funcToken = peek();

        // Parse return type
        std::unique_ptr<Type> returnType = parseType();

        // Parse function name
        expect(TOKEN_IDENTIFIER, "Expected function name after return type");
        Token nameToken = tokens[current - 1];
        std::string name = nameToken.text;

        auto funcDecl = std::make_unique<FunctionDecl>(funcToken.line, std::move(returnType), name);

        // Parse parameters
        expect(LPAREN, "Expected '(' after function name");

        if (!match(RPAREN)) {
            // Parse first parameter
            std::unique_ptr<Type> paramType = parseType();
            expect(TOKEN_IDENTIFIER, "Expected parameter name after type");
            Token paramNameToken = tokens[current - 1];
            funcDecl->parameters.push_back(
                std::make_unique<Parameter>(paramNameToken.line, std::move(paramType),
                                            paramNameToken.text));

            // Parse remaining parameters
            while (match(COMMA)) {
                std::unique_ptr<Type> nextParamType = parseType();
                expect(TOKEN_IDENTIFIER, "Expected parameter name after type");
                Token nextParamNameToken = tokens[current - 1];
                funcDecl->parameters.push_back(
                    std::make_unique<Parameter>(nextParamNameToken.line, std::move(nextParamType),
                                                nextParamNameToken.text));
            }

            expect(RPAREN, "Expected ')' after function parameters");
        }

        // Parse function body
        funcDecl->body = parseBlock();

        return funcDecl;
    }

    std::unique_ptr<Program> Parser::parse() {
        auto program = std::make_unique<Program>();

        // Parse functions and top-level statements
        while (!isAtEnd()) {
            Token token = peek();

            // Check if it's a function declaration (starts with type keyword)
            if (token.type == KW_INT || token.type == KW_LONG ||
                token.type == KW_BOOL || token.type == KW_VOID) {

                bool isVarDecl = false;
                // Check for regular variable: Type ID = ... or Type ID ;
                if (peek(1).type == TOKEN_IDENTIFIER) {
                    if (peek(2).type == OP_ASSIGN || peek(2).type == SEMICOLON) {
                        isVarDecl = true;
                    }
                }
                // Check for array variable: Type [] ID = ... or Type [] ID ;
                else if (peek(1).type == LBRACKET && peek(2).type == RBRACKET &&
                         peek(3).type == TOKEN_IDENTIFIER) {
                    if (peek(4).type == OP_ASSIGN || peek(4).type == SEMICOLON) {
                        isVarDecl = true;
                    }
                }

                // Check if next token is identifier and then '(' (function)
                // vs identifier and then ';' or '=' (variable declaration)
                // We explicitly check !isVarDecl to prioritize variable declarations in case of ambiguity
                if (!isVarDecl && ((peek(1).type == TOKEN_IDENTIFIER && peek(2).type == LPAREN) ||
                    (peek(1).type == LBRACKET && peek(2).type == RBRACKET && 
                     peek(3).type == TOKEN_IDENTIFIER && peek(4).type == LPAREN))) {
                    program->functions.push_back(parseFunction());
                } else {
                    // Top-level variable declaration or statement
                    program->statements.push_back(parseStatement());
                }
            } else {
                // Top-level statement
                program->statements.push_back(parseStatement());
            }
        }

        return program;
    }
} // namespace Compiler
