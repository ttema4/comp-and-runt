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
    *  - type: non-owning pointer to the type of the symbol
     *  - isFunction: true if symbol represents a function
     *  - functionDecl: non-owning pointer to function AST (only for functions)
     *
     * Lifetime and ownership:
     *  - Symbol does not own the pointed-to AST nodes.
     *  - The Type and FunctionDecl instances are owned elsewhere (e.g. by
     *    unique_ptrs in the AST) and MUST outlive all Symbol instances that
     *    reference them.
     *  - Any symbol tables or collections of Symbol objects must be destroyed
     *    before the owning AST nodes are reset or destroyed, to avoid
     *    dangling pointers.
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
