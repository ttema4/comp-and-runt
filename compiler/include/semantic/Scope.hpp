#pragma once
#include <unordered_map>
#include <string>
#include "Symbol.hpp"

namespace Compiler {
    /**
     * Scope represents a lexical scope.
     *
     * Each scope contains a symbol table and a pointer
     * to its parent scope.
     *
     * Used for:
     *  - variable visibility
     *  - function visibility
     *  - block-level scoping
     */
    class Scope {
    private:
        Scope *parent;
        std::unordered_map<std::string, Symbol> symbols;

    public:
        explicit Scope(Scope *parent = nullptr);

        /**
         * Adds a symbol to the current scope.
         * Returns false if symbol already exists in this scope.
         */
        bool define(const Symbol &symbol);

        /**
         * Resolves a symbol by name.
         * Searches in current scope and recursively in parents.
         */
        const Symbol *resolve(const std::string &name);

        Scope *getParent() const;
    };
} // namespace Compiler
