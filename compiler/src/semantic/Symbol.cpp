#include "semantic/Symbol.hpp"

namespace Compiler {
    Symbol::Symbol(const std::string &name,
                   Type *type,
                   bool isFunction,
                   FunctionDecl *funcDecl)
        : name(name),
          type(type),
          isFunction(isFunction),
          functionDecl(funcDecl) {
    }
} // namespace Compiler
