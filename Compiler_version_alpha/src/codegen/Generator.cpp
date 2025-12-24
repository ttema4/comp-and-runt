#include "codegen/Generator.hpp"

#include <iostream>
#include <unordered_map>
#include <vector>
#include <stdexcept>

namespace Compiler {
    static constexpr size_t JUMP_OFFSET_SIZE = 4;

    // Helper: Checks if a statement unconditionally changes control flow (e.g., Return)
    static bool isTerminal(const Statement *stmt) {
        if (!stmt) return false;
        if (dynamic_cast<const ReturnStmt *>(stmt)) return true;
        if (auto blk = dynamic_cast<const BlockStmt *>(stmt)) {
            if (blk->statements.empty()) return false;
            return isTerminal(blk->statements.back().get());
        }
        if (auto ifs = dynamic_cast<const IfStmt *>(stmt)) {
            return isTerminal(ifs->thenBranch.get()) &&
                   (ifs->elseBranch && isTerminal(ifs->elseBranch.get()));
        }
        return false;
    }

    int Generator::createLabel() noexcept {
        return nextLabelId_++;
    }

    void Generator::bindLabel(int labelId,
                              BytecodeEmitter &em,
                              std::unordered_map<int, std::vector<size_t> > &patches,
                              std::unordered_map<int, size_t> &labels) {
        size_t targetPos = em.getPos();
        labels[labelId] = targetPos;

        auto it = patches.find(labelId);
        if (it == patches.end()) return;

        // Back-patch all jumps that targeted this label
        for (size_t patchPos: it->second) {
            // Calculate relative offset from the end of the jump instruction
            int64_t off64 = static_cast<int64_t>(targetPos) - static_cast<int64_t>(patchPos + JUMP_OFFSET_SIZE);
            if (off64 < INT32_MIN || off64 > INT32_MAX) {
                throw std::runtime_error("Jump offset out of 32-bit range");
            }
            em.patchI32At(patchPos, static_cast<int32_t>(off64));
        }
        patches.erase(it);
    }

    // Helper: Jumps to a label. If label is defined, patches now. Else, records for later.
    static void recordPatchOrPatchNow(int labelId,
                                      size_t placeholderPos,
                                      BytecodeEmitter &em,
                                      std::unordered_map<int, std::vector<size_t> > &patches,
                                      std::unordered_map<int, size_t> &labels) {
        auto lit = labels.find(labelId);
        if (lit != labels.end()) {
            // Label already exists, calculate offset immediately
            int64_t off64 = static_cast<int64_t>(lit->second) - static_cast<int64_t>(placeholderPos + JUMP_OFFSET_SIZE);
            if (off64 < INT32_MIN || off64 > INT32_MAX) {
                throw std::runtime_error("Jump offset out of 32-bit range");
            }
            em.patchI32At(placeholderPos, static_cast<int32_t>(off64));
        } else {
            // Record for future resolution
            patches[labelId].push_back(placeholderPos);
        }
    }

    bool Generator::exprProducesValue(const Expression *expr,
                                      const std::unordered_map<std::string, uint16_t> &nameToIdMap) const {
        if (!expr) return false;

        // Literals and variables push values
        if (dynamic_cast<const IntLiteralExpr *>(expr)) return true;
        if (dynamic_cast<const BoolLiteralExpr *>(expr)) return true;
        if (dynamic_cast<const VarExpr *>(expr)) return true;
        if (dynamic_cast<const BinaryExpr *>(expr)) return true;
        if (dynamic_cast<const ArrayAccessExpr *>(expr)) return true;
        if (dynamic_cast<const NewArrayExpr *>(expr)) return true;
        if (dynamic_cast<const ArrayLiteralExpr *>(expr)) return true;

        // Assignments consume values, they don't produce one for the stack in this VM
        if (dynamic_cast<const AssignExpr *>(expr)) return false;

        if (auto call = dynamic_cast<const CallExpr *>(expr)) {
            if (call->name == "print") return false;
            if (call->name == "len") return true;
            if (call->name == "sqrt_upper") return true;

            auto it = functionReturns_.find(call->name);
            if (it != functionReturns_.end()) return it->second;
            return false;
        }

        return false;
    }

    std::filesystem::path Generator::makeOutDir() const {
        std::filesystem::path cwd = std::filesystem::current_path();
        std::filesystem::path parentDir = cwd.parent_path();
        std::filesystem::path out = parentDir / "build";

        std::error_code ec;
        std::filesystem::create_directories(out, ec);

        if (ec) {
            throw std::runtime_error("Failed to create or access build directory: " + ec.message());
        }

        return out;
    }

    void Generator::generate(Program *program) {
        if (!program) throw std::runtime_error("Program is null");

        std::vector<FunctionInfo> funcs;
        std::unordered_map<std::string, uint16_t> nameToId;

        // Define Main function at ID 0
        nameToId["main"] = 0;
        FunctionInfo mainFn;
        mainFn.id = 0;
        mainFn.name = "main";
        mainFn.args = 0;
        mainFn.locals = 0;
        funcs.push_back(mainFn);

        // Map user functions to IDs
        uint16_t nextId = 1;
        for (const auto &fdecl: program->functions) {
            nameToId[fdecl->name] = nextId++;
            FunctionInfo fi;
            fi.id = nameToId[fdecl->name];
            fi.name = fdecl->name;

            if (fdecl->parameters.size() > std::numeric_limits<uint8_t>::max()) {
                throw std::runtime_error("Function '" + fdecl->name +
                                         "' has too many parameters. Maximum allowed is 255.");
            }

            fi.args = static_cast<uint8_t>(fdecl->parameters.size());
            fi.locals = 0;
            funcs.push_back(fi);
        }

        // Analyze return types (void vs valued)
        functionReturns_.clear();
        functionReturns_["main"] = false;
        for (const auto &fdecl: program->functions) {
            bool returnsValue = true;
            if (fdecl->returnType) {
                if (fdecl->returnType->baseType == KW_VOID) returnsValue = false;
            }
            functionReturns_[fdecl->name] = returnsValue;
        }
        functionReturns_["print"] = false;
        functionReturns_["len"] = true;
        functionReturns_["sqrt_upper"] = true;

        // Compile Main
        compileFunction("main", 0, &program->statements, nullptr, funcs[0], nameToId);

        // Compile User Functions
        for (const auto &fdecl: program->functions) {
            uint16_t id = nameToId[fdecl->name];
            auto idx = static_cast<size_t>(id);

            if (idx >= funcs.size()) {
                throw std::runtime_error("Invalid function ID to index mapping in Generator::generate");
            }

            compileFunction(fdecl->name, id, nullptr, fdecl.get(), funcs[idx], nameToId);
        }

        // Save binary output
        std::filesystem::path out = makeOutDir();
        std::filesystem::path binPath = out / "program.bin";
        BytecodeEmitter::saveBin(funcs, binPath.string(), 0);
    }

    void Generator::compileFunction(const std::string &name,
                                    uint16_t id,
                                    const std::vector<std::unique_ptr<Statement> > *stmts,
                                    const FunctionDecl *funcDecl,
                                    FunctionInfo &outFn,
                                    const std::unordered_map<std::string, uint16_t> &nameToIdMap) {
        outFn.id = id;
        outFn.name = name;

        // Reset state for new function
        nextLabelId_ = 1;

        std::vector<uint8_t> buffer;
        BytecodeEmitter em;
        em.setTarget(&buffer);

        std::unordered_map<std::string, uint16_t> locals;
        uint16_t nextLocal = 0;

        // Register parameters as locals
        if (funcDecl) {
            for (const auto &p: funcDecl->parameters) {
                locals[p->name] = nextLocal++;
            }
        }

        std::unordered_map<int, std::vector<size_t> > patches;
        std::unordered_map<int, size_t> labels;

        auto compileList = [&](const std::vector<std::unique_ptr<Statement> > *list) {
            if (!list) return;
            for (const auto &s: *list) {
                compileStatement(s.get(), em, locals, nextLocal, patches, labels, nameToIdMap);
            }
        };

        if (stmts) compileList(stmts);
        if (funcDecl && funcDecl->body) compileList(&funcDecl->body->statements);

        // Ensure proper termination
        if (id == 0) {
            em.emitOp(OpCode::HALT);
        } else {
            if (buffer.empty() || buffer.back() != static_cast<uint8_t>(OpCode::RET)) {
                em.emitOp(OpCode::RET);
            }
        }

        // Validate all labels were resolved
        if (!patches.empty()) {
            for (const auto &kv: patches) {
                if (labels.find(kv.first) == labels.end()) {
                    throw std::runtime_error("Unresolved label in function " + name);
                }
            }
        }

        outFn.bytecode = std::move(buffer);
        outFn.locals = nextLocal;
    }

    void Generator::compileStatement(const Statement *stmt,
                                     BytecodeEmitter &em,
                                     std::unordered_map<std::string, uint16_t> &locals,
                                     uint16_t &nextLocal,
                                     std::unordered_map<int, std::vector<size_t> > &patches,
                                     std::unordered_map<int, size_t> &labels,
                                     const std::unordered_map<std::string, uint16_t> &nameToIdMap) {
        if (!stmt) return;

        // 1. Expression Statement (e.g. function call)
        if (auto es = dynamic_cast<const ExprStmt *>(stmt)) {
            bool isPrint = false;
            if (auto call = dynamic_cast<const CallExpr *>(es->expression.get())) {
                if (call->name == "print") {
                    isPrint = true;
                }
            }

            compileExpression(es->expression.get(), em, locals, nextLocal, patches, labels, nameToIdMap);

            // Clean stack if expression produced a value but it's not used
            bool produces = exprProducesValue(es->expression.get(), nameToIdMap);
            if (produces && !isPrint) {
                em.emitOp(OpCode::POP);
            }
            return;
        }

        // 2. Return Statement
        if (auto ret = dynamic_cast<const ReturnStmt *>(stmt)) {
            if (ret->value) {
                compileExpression(ret->value.get(), em, locals, nextLocal, patches, labels, nameToIdMap);
            }
            em.emitOp(OpCode::RET);
            return;
        }

        // 3. Variable Declaration
        if (auto vd = dynamic_cast<const VarDeclStmt *>(stmt)) {
            if (locals.find(vd->name) == locals.end()) {
                locals[vd->name] = nextLocal++;
            }
            if (vd->initializer) {
                compileExpression(vd->initializer.get(), em, locals, nextLocal, patches, labels, nameToIdMap);
                em.emitOp(OpCode::STORE_VAR);
                em.emitU16(static_cast<uint16_t>(locals[vd->name]));
            }
            return;
        }

        // 4. Block
        if (auto blk = dynamic_cast<const BlockStmt *>(stmt)) {
            for (const auto &s: blk->statements) {
                compileStatement(s.get(), em, locals, nextLocal, patches, labels, nameToIdMap);
            }
            return;
        }

        // 5. If Statement
        if (auto ifs = dynamic_cast<const IfStmt *>(stmt)) {
            int elseLabel = createLabel();
            int endLabel = createLabel();

            compileExpression(ifs->condition.get(), em, locals, nextLocal, patches, labels, nameToIdMap);
            em.emitOp(OpCode::JZ);
            size_t jumpZeroPosition = em.emitPlaceholderI32();

            // Patch jump destination based on existence of else branch
            if (ifs->elseBranch) {
                recordPatchOrPatchNow(elseLabel, jumpZeroPosition, em, patches, labels);
            } else {
                recordPatchOrPatchNow(endLabel, jumpZeroPosition, em, patches, labels);
            }

            compileStatement(ifs->thenBranch.get(), em, locals, nextLocal, patches, labels, nameToIdMap);

            if (ifs->elseBranch) {
                // If the then-branch doesn't return unconditionally, we need a jump to end
                bool thenIsTerminal = isTerminal(ifs->thenBranch.get());
                if (!thenIsTerminal) {
                    em.emitOp(OpCode::JMP);
                    size_t jmpPos = em.emitPlaceholderI32();
                    recordPatchOrPatchNow(endLabel, jmpPos, em, patches, labels);
                }

                bindLabel(elseLabel, em, patches, labels);
                compileStatement(ifs->elseBranch.get(), em, locals, nextLocal, patches, labels, nameToIdMap);
            }

            bindLabel(endLabel, em, patches, labels);
            return;
        }

        // 6. While Loop
        if (auto whileStmt = dynamic_cast<const WhileStmt *>(stmt)) {
            int startLabel = createLabel();
            int endLabel = createLabel();

            bindLabel(startLabel, em, patches, labels);

            compileExpression(whileStmt->condition.get(), em, locals, nextLocal, patches, labels, nameToIdMap);
            em.emitOp(OpCode::JZ);
            size_t patchPosition = em.emitPlaceholderI32();
            recordPatchOrPatchNow(endLabel, patchPosition, em, patches, labels);

            compileStatement(whileStmt->body.get(), em, locals, nextLocal, patches, labels, nameToIdMap);

            // Loop back to start
            em.emitOp(OpCode::JMP);
            size_t backPos = em.emitPlaceholderI32();
            recordPatchOrPatchNow(startLabel, backPos, em, patches, labels);

            bindLabel(endLabel, em, patches, labels);
            return;
        }

        // 7. For Loop
        if (auto forStmt = dynamic_cast<const ForStmt *>(stmt)) {
            if (forStmt->init) compileStatement(forStmt->init.get(), em, locals, nextLocal, patches, labels,
                                                nameToIdMap);

            int conditionLabel = createLabel();
            int endLabel = createLabel();
            int incrementLabel = createLabel();

            bindLabel(conditionLabel, em, patches, labels);
            if (forStmt->condition) {
                compileExpression(forStmt->condition.get(), em, locals, nextLocal, patches, labels, nameToIdMap);
                em.emitOp(OpCode::JZ);
                size_t patchPosition = em.emitPlaceholderI32();
                recordPatchOrPatchNow(endLabel, patchPosition, em, patches, labels);
            }

            compileStatement(forStmt->body.get(), em, locals, nextLocal, patches, labels, nameToIdMap);

            bindLabel(incrementLabel, em, patches, labels);
            if (forStmt->increment) {
                compileExpression(forStmt->increment.get(), em, locals, nextLocal, patches, labels, nameToIdMap);
                // Pop result of increment expression if any
                bool incProduces = exprProducesValue(forStmt->increment.get(), nameToIdMap);
                if (incProduces) {
                    em.emitOp(OpCode::POP);
                }
            }

            em.emitOp(OpCode::JMP);
            size_t backPos = em.emitPlaceholderI32();
            recordPatchOrPatchNow(conditionLabel, backPos, em, patches, labels);

            bindLabel(endLabel, em, patches, labels);
            return;
        }
    }

    void Generator::compileExpression(const Expression *expr,
                                      BytecodeEmitter &em,
                                      std::unordered_map<std::string, uint16_t> &locals,
                                      uint16_t &nextLocal,
                                      std::unordered_map<int, std::vector<size_t> > &patches,
                                      std::unordered_map<int, size_t> &labels,
                                      const std::unordered_map<std::string, uint16_t> &nameToIdMap) {
        if (!expr) return;

        // Literals
        if (auto lit = dynamic_cast<const IntLiteralExpr *>(expr)) {
            em.emitOp(OpCode::LOAD_CONST);
            em.emitI64(static_cast<int64_t>(lit->value));
            return;
        }

        if (auto bl = dynamic_cast<const BoolLiteralExpr *>(expr)) {
            em.emitOp(OpCode::LOAD_CONST);
            em.emitI64(static_cast<int64_t>(bl->value ? 1 : 0));
            return;
        }

        // Variable Access
        if (auto var = dynamic_cast<const VarExpr *>(expr)) {
            auto it = locals.find(var->name);
            if (it != locals.end()) {
                em.emitOp(OpCode::LOAD_VAR);
                em.emitU16(it->second);
            } else {
                throw std::runtime_error("Undefined variable referenced: " + var->name); //
            }
            return;
        }

        // Function Call
        if (auto call = dynamic_cast<const CallExpr *>(expr)) {
            for (const auto &a: call->arguments) {
                compileExpression(a.get(), em, locals, nextLocal, patches, labels, nameToIdMap);
            }

            if (call->name == "print") {
                em.emitOp(OpCode::PRINT);
                return;
            }
            if (call->name == "len") {
                em.emitOp(OpCode::LEN);
                return;
            }
            if (call->name == "sqrt_upper") {
                em.emitOp(OpCode::SQRT);
                return;
            }

            auto it = nameToIdMap.find(call->name);
            if (it == nameToIdMap.end()) {
                throw std::runtime_error("Undefined function referenced: " + call->name);
            }

            uint16_t fid = it->second;
            em.emitOp(OpCode::CALL);
            em.emitU16(fid);
            return;
        }

        // Binary Operations
        if (auto bin = dynamic_cast<const BinaryExpr *>(expr)) {
            compileExpression(bin->left.get(), em, locals, nextLocal, patches, labels, nameToIdMap);
            compileExpression(bin->right.get(), em, locals, nextLocal, patches, labels, nameToIdMap);
            switch (bin->op) {
                case OP_PLUS: em.emitOp(OpCode::ADD);
                    break;
                case OP_MINUS: em.emitOp(OpCode::SUB);
                    break;
                case OP_MUL: em.emitOp(OpCode::MUL);
                    break;
                case OP_DIV: em.emitOp(OpCode::DIV);
                    break;
                case OP_MOD: em.emitOp(OpCode::MOD);
                    break;
                case OP_EQ: em.emitOp(OpCode::CMP_EQ);
                    break;
                case OP_NE: em.emitOp(OpCode::CMP_NE);
                    break;
                case OP_LT: em.emitOp(OpCode::CMP_LT);
                    break;
                case OP_LE: em.emitOp(OpCode::CMP_LE);
                    break;
                case OP_GT: em.emitOp(OpCode::CMP_GT);
                    break;
                case OP_GE: em.emitOp(OpCode::CMP_GE);
                    break;
                default: break;
            }
            return;
        }

        // Array Access
        if (auto arr = dynamic_cast<const ArrayAccessExpr *>(expr)) {
            compileExpression(arr->array.get(), em, locals, nextLocal, patches, labels, nameToIdMap);
            compileExpression(arr->index.get(), em, locals, nextLocal, patches, labels, nameToIdMap);
            em.emitOp(OpCode::GET_EL);
            return;
        }

        // Array Creation (sized)
        if (auto na = dynamic_cast<const NewArrayExpr *>(expr)) {
            compileExpression(na->size.get(), em, locals, nextLocal, patches, labels, nameToIdMap);
            em.emitOp(OpCode::NEW_ARR);
            return;
        }

        // Array Literal
        if (auto al = dynamic_cast<const ArrayLiteralExpr *>(expr)) {
            for (const auto &elem: al->elements) {
                compileExpression(elem.get(), em, locals, nextLocal, patches, labels, nameToIdMap);
            }
            size_t arraySize = al->elements.size();

            if (arraySize > std::numeric_limits<uint32_t>::max()) {
                throw std::runtime_error("Array literal size exceeds maximum limit of 2^32 elements.");
            }

            em.emitOp(OpCode::NEW_ARR_LIT);
            em.emitU32(static_cast<uint32_t>(arraySize));
            return;
        }

        // Assignment
        if (auto assign = dynamic_cast<const AssignExpr *>(expr)) {
            if (auto var = dynamic_cast<const VarExpr *>(assign->target.get())) {
                compileExpression(assign->value.get(), em, locals, nextLocal, patches, labels, nameToIdMap);

                auto it = locals.find(var->name);
                if (it == locals.end()) {
                    throw std::runtime_error("Undefined variable in assignment: " + var->name);
                }

                em.emitOp(OpCode::STORE_VAR);
                em.emitU16(it->second);
            } else if (auto acc = dynamic_cast<const ArrayAccessExpr *>(assign->target.get())) {
                // Stack layout for SET_EL: [ref, idx, val]
                compileExpression(acc->array.get(), em, locals, nextLocal, patches, labels, nameToIdMap);
                compileExpression(acc->index.get(), em, locals, nextLocal, patches, labels, nameToIdMap);
                compileExpression(assign->value.get(), em, locals, nextLocal, patches, labels, nameToIdMap);
                em.emitOp(OpCode::SET_EL);
            }
            return;
        }
    }
} // namespace Compiler
