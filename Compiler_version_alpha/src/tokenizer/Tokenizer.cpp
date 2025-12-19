#include "tokenizer/Tokenizer.hpp"
#include <cstring>
#include <cctype>

namespace Compiler {
    Tokenizer::Tokenizer(const char *source) : src(source), pos(0), line(1) {
        len = std::strlen(source);
    }

    // look at the current character without moving the pointer
    char Tokenizer::peek() const {
        if (pos >= len) return '\0';
        return src[pos];
    }

    // get the current character and move the pointer forward
    char Tokenizer::advance() {
        if (pos >= len) return '\0';
        return src[pos++];
    }

    // ignore whitespaces and comments
    void Tokenizer::skipWhitespaceAndComments() {
        while (pos < len) {
            char c = peek();
            if (c == ' ' || c == '\t' || c == '\r') {
                advance();
            } else if (c == '\n') {
                line++; // increment line counter
                advance();
            } else if (c == '/' && pos + 1 < len && src[pos + 1] == '/') {
                // skip single-line comments
                while (pos < len && peek() != '\n') advance();
            } else {
                break;
            }
        }
    }

    Token Tokenizer::next() {
        skipWhitespaceAndComments();

        Token token;
        token.line = line;

        // check for end of source code
        if (pos >= len) {
            token.type = TOKEN_EOF;
            return token;
        }

        char c = peek();

        // identifiers and keywords
        if (isalpha(c) || c == '_') {
            size_t start = pos;
            while (isalnum(peek()) || peek() == '_') advance();

            token.text = std::string(src + start, pos - start);

            // match text against keywords
            if (token.text == "if") token.type = KW_IF;
            else if (token.text == "else") token.type = KW_ELSE;
            else if (token.text == "while") token.type = KW_WHILE;
            else if (token.text == "for") token.type = KW_FOR;
            else if (token.text == "int") token.type = KW_INT;
            else if (token.text == "long") token.type = KW_LONG;
            else if (token.text == "void") token.type = KW_VOID;
            else if (token.text == "bool") token.type = KW_BOOL;
            else if (token.text == "return") token.type = KW_RETURN;
            else if (token.text == "new") token.type = KW_NEW;
            else if (token.text == "true") {
                token.type = KW_TRUE;
                token.intValue = 1;
            } else if (token.text == "false") {
                token.type = KW_FALSE;
                token.intValue = 0;
            } else token.type = TOKEN_IDENTIFIER;

            return token;
        }

        // numbers (long long)
        if (isdigit(c)) {
            size_t start = pos;
            while (isdigit(peek())) advance();
            token.text = std::string(src + start, pos - start);
            token.type = TOKEN_INT_LITERAL;

            try {
                token.intValue = std::stoll(token.text); // safe conversion to 64-bit integer
            } catch (...) {
                token.intValue = 0; // handle overflow or errors
            }
            return token;
        }

        // operators and symbols
        advance(); // consume the first character
        token.text = std::string(1, c);

        switch (c) {
            case '(': token.type = LPAREN;
                break;
            case ')': token.type = RPAREN;
                break;
            case '{': token.type = LBRACE;
                break;
            case '}': token.type = RBRACE;
                break;
            case '[': token.type = LBRACKET;
                break;
            case ']': token.type = RBRACKET;
                break;
            case ';': token.type = SEMICOLON;
                break;
            case ',': token.type = COMMA;
                break;
            case '+': token.type = OP_PLUS;
                break;
            case '-': token.type = OP_MINUS;
                break;
            case '*': token.type = OP_MUL;
                break;
            case '/': token.type = OP_DIV;
                break;
            case '%': token.type = OP_MOD;
                break;
            case '&':
                if (peek() == '&') {
                    // check for equality logical and &&
                    advance();
                    token.type = OP_LAND;
                    token.text = "&&";
                } else {
                    token.type = TOKEN_UNKNOWN;
                }
                break;

            case '|':
                if (peek() == '|') {
                    // check for equality logical or ||
                    advance();
                    token.type = OP_LOR;
                    token.text = "||";
                } else {
                    token.type = TOKEN_UNKNOWN;
                }
                break;
            case '=':
                if (peek() == '=') {
                    // check for equality ==
                    advance();
                    token.type = OP_EQ;
                    token.text = "==";
                } else token.type = OP_ASSIGN;
                break;
            case '!':
                if (peek() == '=') {
                    // check for inequality !=
                    advance();
                    token.type = OP_NE;
                    token.text = "!=";
                } else token.type = TOKEN_UNKNOWN;
                break;
            case '<':
                if (peek() == '=') {
                    // check for less or equal <=
                    advance();
                    token.type = OP_LE;
                    token.text = "<=";
                } else token.type = OP_LT;
                break;
            case '>':
                if (peek() == '=') {
                    // check for greater or equal >=
                    advance();
                    token.type = OP_GE;
                    token.text = ">=";
                } else token.type = OP_GT;
                break;
            default:
                token.type = TOKEN_UNKNOWN;
        }

        return token;
    }
} // namespace Compiler
