#pragma once
#include "Token.hpp"

namespace Compiler {
    class Tokenizer {
    private:
        const char *src;
        size_t pos;
        size_t len;
        int line;

        void skipWhitespaceAndComments();

        char peek() const;

        char advance();

    public:
        Tokenizer(const char *source);

        Token next();
    };
} // namespace Compiler
