#include "semantic/Scope.hpp"

namespace Compiler {
    Scope::Scope(Scope *parent)
        : parent(parent) {
    }

    bool Scope::define(const Symbol &symbol) {
        if (symbols.count(symbol.name)) {
            return false;
        }
        symbols.emplace(symbol.name, symbol);
        return true;
    }

    Symbol *Scope::resolve(const std::string &name) {
        auto it = symbols.find(name);
        if (it != symbols.end()) {
            return new Symbol(it->second);
        }
        if (parent) {
            return parent->resolve(name);
        }
        return nullptr;
    }

    Scope *Scope::getParent() const {
        return parent;
    }
} // namespace Compiler
