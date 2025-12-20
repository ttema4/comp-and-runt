#pragma once
#include <string>
#include "parser/AST.hpp"

namespace Compiler {

    /**
     * Symbol represents a named entity in the program.
     *
     * A symbol can represent:
     *  - a variable
     *  - a function
     *
     * Fields:
     *  - name: identifier name
     *  - type: type of the symbol
     *  - isFunction: true if symbol represents a function
     *  - functionDecl: pointer to function AST (only for functions)
     */
    struct Symbol {
        std::string name;
        Type* type;
        bool isFunction;
        FunctionDecl* functionDecl;

        Symbol(const std::string& name,
               Type* type,
               bool isFunction = false,
               FunctionDecl* funcDecl = nullptr);
    };

} // namespace Compiler
