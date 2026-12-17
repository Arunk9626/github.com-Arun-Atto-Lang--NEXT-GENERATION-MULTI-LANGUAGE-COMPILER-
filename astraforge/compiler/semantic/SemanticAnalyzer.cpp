#include "SemanticAnalyzer.hpp"

namespace astra {

bool SemanticAnalyzer::hasErrors() const {
    for (const auto& d : diagnostics_) {
        if (d.severity == "error") return true;
    }
    return false;
}

AstraType SemanticAnalyzer::resolveTypeName(const std::string& name, const SourceLocation& loc) {
    if (name == "int") return AstraType::makeInt();
    if (name == "float") return AstraType::makeFloat();
    if (name == "bool") return AstraType::makeBool();
    if (name == "string") return AstraType::makeString();
    if (name == "void") return AstraType::makeVoid();
    if (structs_.count(name)) return AstraType::makeStruct(name);
    diagnostics_.push_back({"error", loc.line, loc.column, "Unknown type '" + name + "'"});
    return AstraType::makeError();
}

void SemanticAnalyzer::pushScope() { scopes_.emplace_back(); }
void SemanticAnalyzer::popScope() { scopes_.pop_back(); }

bool SemanticAnalyzer::declareVar(const VarSymbol& sym) {
    auto& top = scopes_.back();
    if (top.count(sym.name)) {
        diagnostics_.push_back({"error", sym.loc.line, sym.loc.column,
                                "Redeclaration of variable '" + sym.name + "' in current scope"});
        return false;
    }
    top[sym.name] = sym;
    return true;
}

const VarSymbol* SemanticAnalyzer::lookupVar(const std::string& name) const {
    for (auto it = scopes_.rbegin(); it != scopes_.rend(); ++it) {
        auto found = it->find(name);
        if (found != it->end()) return &found->second;
    }
    return nullptr;
}

bool SemanticAnalyzer::analyze(Program& program) {
    // 1. Register all structs
    for (auto& st : program.structs) {
        if (structs_.count(st.name)) {
            diagnostics_.push_back({"error", st.loc.line, st.loc.column,
                                    "Duplicate struct definition '" + st.name + "'"});
            continue;
        }
        structs_[st.name] = &st;
    }

    // Resolve struct fields
    for (auto& st : program.structs) {
        for (auto& fld : st.fields) {
            fld.resolvedType = resolveTypeName(fld.typeName, fld.loc);
        }
    }

    // 2. Register all function signatures
    for (auto& fn : program.functions) {
        if (fn.name == "print") {
            diagnostics_.push_back({"error", fn.loc.line, fn.loc.column,
                                    "Cannot redefine built-in function 'print'"});
            continue;
        }
        if (functions_.count(fn.name)) {
            diagnostics_.push_back({"error", fn.loc.line, fn.loc.column,
                                    "Duplicate function definition '" + fn.name + "'"});
            continue;
        }
        for (auto& p : fn.params) {
            p.resolvedType = resolveTypeName(p.typeName, p.loc);
        }
        fn.resolvedReturnType = resolveTypeName(fn.returnTypeName, fn.loc);
        functions_[fn.name] = &fn;
    }

    // Check entry point `main() -> int`
    auto mainIt = functions_.find("main");
    if (mainIt == functions_.end()) {
        diagnostics_.push_back({"error", 1, 1, "Missing entry function 'fn main() -> int'"});
    } else if (mainIt->second->resolvedReturnType != AstraType::makeInt()) {
        diagnostics_.push_back({"error", mainIt->second->loc.line, mainIt->second->loc.column,
                                "Entry function 'main' must return 'int'"});
    }

    // 3. Analyze function bodies
    for (auto& fn : program.functions) {
        analyzeFunction(fn);
    }

    return !hasErrors();
}

void SemanticAnalyzer::analyzeFunction(FunctionDecl& fn) {
    pushScope();
    for (const auto& p : fn.params) {
        declareVar({p.name, p.resolvedType, false, p.loc});
    }
    if (fn.body) {
        analyzeBlock(*fn.body, fn.resolvedReturnType);
        if (fn.resolvedReturnType != AstraType::makeVoid() && !blockGuaranteesReturn(*fn.body)) {
            diagnostics_.push_back({"error", fn.loc.line, fn.loc.column,
                                    "Function '" + fn.name + "' may exit without returning a value of type '" +
                                        fn.resolvedReturnType.toString() + "'"});
        }
    }
    popScope();
}

bool SemanticAnalyzer::blockGuaranteesReturn(const BlockStmt& block) const {
    for (const auto& s : block.statements) {
        if (dynamic_cast<const ReturnStmt*>(s.get())) return true;
        if (const auto* ifS = dynamic_cast<const IfStmt*>(s.get())) {
            if (ifS->thenBranch && ifS->elseBranch &&
                blockGuaranteesReturn(*ifS->thenBranch) && blockGuaranteesReturn(*ifS->elseBranch)) {
                return true;
            }
        }
        if (const auto* b = dynamic_cast<const BlockStmt*>(s.get())) {
            if (blockGuaranteesReturn(*b)) return true;
        }
    }
    return false;
}

void SemanticAnalyzer::analyzeBlock(BlockStmt& block, const AstraType& expectedReturn) {
    pushScope();
    for (auto& stmt : block.statements) {
        analyzeStmt(*stmt, expectedReturn);
    }
    popScope();
}

void SemanticAnalyzer::analyzeStmt(Stmt& stmt, const AstraType& expectedReturn) {
    if (auto* letS = dynamic_cast<LetStmt*>(&stmt)) {
        AstraType initType = analyzeExpr(*letS->initializer);
        if (!letS->typeAnnotation.empty()) {
            AstraType declared = resolveTypeName(letS->typeAnnotation, letS->loc);
            letS->resolvedType = declared;
            if (!initType.isError() && !declared.isError() && initType != declared) {
                diagnostics_.push_back({"error", letS->loc.line, letS->loc.column,
                                        "Type mismatch in declaration of '" + letS->name + "': expected '" +
                                            declared.toString() + "', got '" + initType.toString() + "'"});
            }
        } else {
            letS->resolvedType = initType;
        }
        declareVar({letS->name, letS->resolvedType, letS->isConst, letS->loc});
        return;
    }

    if (auto* assignS = dynamic_cast<AssignStmt*>(&stmt)) {
        const VarSymbol* sym = lookupVar(assignS->targetName);
        if (!sym) {
            diagnostics_.push_back({"error", assignS->loc.line, assignS->loc.column,
                                    "Undefined variable '" + assignS->targetName + "'"});
            analyzeExpr(*assignS->value);
            return;
        }
        if (sym->isConst) {
            diagnostics_.push_back({"error", assignS->loc.line, assignS->loc.column,
                                    "Cannot reassign constant '" + assignS->targetName + "'"});
        }
        AstraType valType = analyzeExpr(*assignS->value);
        if (assignS->fieldName.empty()) {
            if (!valType.isError() && !sym->type.isError() && valType != sym->type) {
                diagnostics_.push_back({"error", assignS->loc.line, assignS->loc.column,
                                        "Cannot assign '" + valType.toString() + "' to variable '" +
                                            assignS->targetName + "' of type '" + sym->type.toString() + "'"});
            }
        } else {
            if (sym->type.kind != TypeKind::Struct) {
                diagnostics_.push_back({"error", assignS->loc.line, assignS->loc.column,
                                        "Cannot access field '" + assignS->fieldName + "' on non-struct type '" +
                                            sym->type.toString() + "'"});
            } else {
                auto stIt = structs_.find(sym->type.name);
                if (stIt != structs_.end()) {
                    bool found = false;
                    for (const auto& f : stIt->second->fields) {
                        if (f.name == assignS->fieldName) {
                            found = true;
                            if (!valType.isError() && valType != f.resolvedType) {
                                diagnostics_.push_back({"error", assignS->loc.line, assignS->loc.column,
                                                        "Field '" + f.name + "' expects '" + f.resolvedType.toString() +
                                                            "', got '" + valType.toString() + "'"});
                            }
                            break;
                        }
                    }
                    if (!found) {
                        diagnostics_.push_back({"error", assignS->loc.line, assignS->loc.column,
                                                "Struct '" + sym->type.name + "' has no field '" + assignS->fieldName + "'"});
                    }
                }
            }
        }
        return;
    }

    if (auto* retS = dynamic_cast<ReturnStmt*>(&stmt)) {
        if (retS->value) {
            AstraType retType = analyzeExpr(*retS->value);
            if (expectedReturn == AstraType::makeVoid()) {
                diagnostics_.push_back({"error", retS->loc.line, retS->loc.column,
                                        "Void function cannot return a value"});
            } else if (!retType.isError() && !expectedReturn.isError() && retType != expectedReturn) {
                diagnostics_.push_back({"error", retS->loc.line, retS->loc.column,
                                        "Return type mismatch: expected '" + expectedReturn.toString() +
                                            "', got '" + retType.toString() + "'"});
            }
        } else if (expectedReturn != AstraType::makeVoid()) {
            diagnostics_.push_back({"error", retS->loc.line, retS->loc.column,
                                    "Expected return value of type '" + expectedReturn.toString() + "'"});
        }
        return;
    }

    if (auto* ifS = dynamic_cast<IfStmt*>(&stmt)) {
        AstraType condType = analyzeExpr(*ifS->condition);
        if (!condType.isError() && condType != AstraType::makeBool()) {
            diagnostics_.push_back({"error", ifS->loc.line, ifS->loc.column,
                                    "Condition in 'if' must be 'bool', got '" + condType.toString() + "'"});
        }
        if (ifS->thenBranch) analyzeBlock(*ifS->thenBranch, expectedReturn);
        if (ifS->elseBranch) analyzeBlock(*ifS->elseBranch, expectedReturn);
        return;
    }

    if (auto* whileS = dynamic_cast<WhileStmt*>(&stmt)) {
        AstraType condType = analyzeExpr(*whileS->condition);
        if (!condType.isError() && condType != AstraType::makeBool()) {
            diagnostics_.push_back({"error", whileS->loc.line, whileS->loc.column,
                                    "Condition in 'while' must be 'bool', got '" + condType.toString() + "'"});
        }
        if (whileS->body) analyzeBlock(*whileS->body, expectedReturn);
        return;
    }

    if (auto* blockS = dynamic_cast<BlockStmt*>(&stmt)) {
        analyzeBlock(*blockS, expectedReturn);
        return;
    }

    if (auto* exprS = dynamic_cast<ExprStmt*>(&stmt)) {
        analyzeExpr(*exprS->expr);
        return;
    }
}

AstraType SemanticAnalyzer::analyzeExpr(Expr& expr) {
    if (dynamic_cast<IntLiteralExpr*>(&expr)) {
        expr.resolvedType = AstraType::makeInt();
        return expr.resolvedType;
    }
    if (dynamic_cast<FloatLiteralExpr*>(&expr)) {
        expr.resolvedType = AstraType::makeFloat();
        return expr.resolvedType;
    }
    if (dynamic_cast<BoolLiteralExpr*>(&expr)) {
        expr.resolvedType = AstraType::makeBool();
        return expr.resolvedType;
    }
    if (dynamic_cast<StringLiteralExpr*>(&expr)) {
        expr.resolvedType = AstraType::makeString();
        return expr.resolvedType;
    }
    if (auto* id = dynamic_cast<IdentExpr*>(&expr)) {
        const VarSymbol* sym = lookupVar(id->name);
        if (!sym) {
            diagnostics_.push_back({"error", id->loc.line, id->loc.column,
                                    "Undefined identifier '" + id->name + "'"});
            expr.resolvedType = AstraType::makeError();
            return expr.resolvedType;
        }
        expr.resolvedType = sym->type;
        return expr.resolvedType;
    }
    if (auto* un = dynamic_cast<UnaryExpr*>(&expr)) {
        AstraType opType = analyzeExpr(*un->operand);
        if (opType.isError()) {
            expr.resolvedType = AstraType::makeError();
            return expr.resolvedType;
        }
        if (un->op == "-") {
            if (!opType.isNumeric()) {
                diagnostics_.push_back({"error", un->loc.line, un->loc.column,
                                        "Unary '-' requires numeric operand, got '" + opType.toString() + "'"});
                expr.resolvedType = AstraType::makeError();
                return expr.resolvedType;
            }
            expr.resolvedType = opType;
            return expr.resolvedType;
        }
        if (un->op == "!") {
            if (opType != AstraType::makeBool()) {
                diagnostics_.push_back({"error", un->loc.line, un->loc.column,
                                        "Unary '!' requires 'bool' operand, got '" + opType.toString() + "'"});
                expr.resolvedType = AstraType::makeError();
                return expr.resolvedType;
            }
            expr.resolvedType = AstraType::makeBool();
            return expr.resolvedType;
        }
    }
    if (auto* bin = dynamic_cast<BinaryExpr*>(&expr)) {
        AstraType lt = analyzeExpr(*bin->left);
        AstraType rt = analyzeExpr(*bin->right);
        if (lt.isError() || rt.isError()) {
            expr.resolvedType = AstraType::makeError();
            return expr.resolvedType;
        }
        if (bin->op == "+" || bin->op == "-" || bin->op == "*" || bin->op == "/" || bin->op == "%") {
            if (bin->op == "+" && lt == AstraType::makeString() && rt == AstraType::makeString()) {
                expr.resolvedType = AstraType::makeString();
                return expr.resolvedType;
            }
            if (lt != rt || !lt.isNumeric()) {
                diagnostics_.push_back({"error", bin->loc.line, bin->loc.column,
                                        "Operator '" + bin->op + "' cannot be applied to '" +
                                            lt.toString() + "' and '" + rt.toString() + "'"});
                expr.resolvedType = AstraType::makeError();
                return expr.resolvedType;
            }
            if (bin->op == "%" && lt != AstraType::makeInt()) {
                diagnostics_.push_back({"error", bin->loc.line, bin->loc.column,
                                        "Operator '%' requires 'int' operands"});
                expr.resolvedType = AstraType::makeError();
                return expr.resolvedType;
            }
            expr.resolvedType = lt;
            return expr.resolvedType;
        }
        if (bin->op == "<" || bin->op == "<=" || bin->op == ">" || bin->op == ">=") {
            if (lt != rt || !lt.isNumeric()) {
                diagnostics_.push_back({"error", bin->loc.line, bin->loc.column,
                                        "Comparison '" + bin->op + "' requires matching numeric operands"});
                expr.resolvedType = AstraType::makeError();
                return expr.resolvedType;
            }
            expr.resolvedType = AstraType::makeBool();
            return expr.resolvedType;
        }
        if (bin->op == "==" || bin->op == "!=") {
            if (lt != rt) {
                diagnostics_.push_back({"error", bin->loc.line, bin->loc.column,
                                        "Equality '" + bin->op + "' requires matching types, got '" +
                                            lt.toString() + "' and '" + rt.toString() + "'"});
                expr.resolvedType = AstraType::makeError();
                return expr.resolvedType;
            }
            expr.resolvedType = AstraType::makeBool();
            return expr.resolvedType;
        }
        if (bin->op == "&&" || bin->op == "||") {
            if (lt != AstraType::makeBool() || rt != AstraType::makeBool()) {
                diagnostics_.push_back({"error", bin->loc.line, bin->loc.column,
                                        "Logical operator '" + bin->op + "' requires 'bool' operands"});
                expr.resolvedType = AstraType::makeError();
                return expr.resolvedType;
            }
            expr.resolvedType = AstraType::makeBool();
            return expr.resolvedType;
        }
    }
    if (auto* call = dynamic_cast<CallExpr*>(&expr)) {
        if (call->callee == "print") {
            if (call->args.empty()) {
                diagnostics_.push_back({"error", call->loc.line, call->loc.column,
                                        "Builtin 'print' expects at least 1 argument"});
            }
            for (auto& arg : call->args) {
                AstraType t = analyzeExpr(*arg);
                if (!t.isError() && t.kind == TypeKind::Void) {
                    diagnostics_.push_back({"error", arg->loc.line, arg->loc.column,
                                            "Cannot pass 'void' value to 'print'"});
                }
            }
            expr.resolvedType = AstraType::makeVoid();
            return expr.resolvedType;
        }
        auto fnIt = functions_.find(call->callee);
        if (fnIt == functions_.end()) {
            diagnostics_.push_back({"error", call->loc.line, call->loc.column,
                                    "Undefined function '" + call->callee + "'"});
            for (auto& a : call->args) analyzeExpr(*a);
            expr.resolvedType = AstraType::makeError();
            return expr.resolvedType;
        }
        const FunctionDecl* target = fnIt->second;
        if (call->args.size() != target->params.size()) {
            diagnostics_.push_back({"error", call->loc.line, call->loc.column,
                                    "Function '" + call->callee + "' expects " +
                                        std::to_string(target->params.size()) + " argument(s), got " +
                                        std::to_string(call->args.size())});
        }
        for (size_t i = 0; i < call->args.size(); ++i) {
            AstraType argT = analyzeExpr(*call->args[i]);
            if (i < target->params.size() && !argT.isError() && !target->params[i].resolvedType.isError() &&
                argT != target->params[i].resolvedType) {
                diagnostics_.push_back({"error", call->args[i]->loc.line, call->args[i]->loc.column,
                                        "Argument " + std::to_string(i + 1) + " of '" + call->callee +
                                            "' expects '" + target->params[i].resolvedType.toString() +
                                            "', got '" + argT.toString() + "'"});
            }
        }
        expr.resolvedType = target->resolvedReturnType;
        return expr.resolvedType;
    }
    if (auto* acc = dynamic_cast<FieldAccessExpr*>(&expr)) {
        AstraType objType = analyzeExpr(*acc->object);
        if (objType.isError()) {
            expr.resolvedType = AstraType::makeError();
            return expr.resolvedType;
        }
        if (objType.kind != TypeKind::Struct) {
            diagnostics_.push_back({"error", acc->loc.line, acc->loc.column,
                                    "Cannot access field '" + acc->field + "' on non-struct type '" +
                                        objType.toString() + "'"});
            expr.resolvedType = AstraType::makeError();
            return expr.resolvedType;
        }
        auto stIt = structs_.find(objType.name);
        if (stIt != structs_.end()) {
            for (const auto& f : stIt->second->fields) {
                if (f.name == acc->field) {
                    expr.resolvedType = f.resolvedType;
                    return expr.resolvedType;
                }
            }
        }
        diagnostics_.push_back({"error", acc->loc.line, acc->loc.column,
                                "Struct '" + objType.name + "' has no field '" + acc->field + "'"});
        expr.resolvedType = AstraType::makeError();
        return expr.resolvedType;
    }
    if (auto* init = dynamic_cast<StructInitExpr*>(&expr)) {
        auto stIt = structs_.find(init->structName);
        if (stIt == structs_.end()) {
            diagnostics_.push_back({"error", init->loc.line, init->loc.column,
                                    "Unknown struct '" + init->structName + "'"});
            for (auto& kv : init->fields) analyzeExpr(*kv.second);
            expr.resolvedType = AstraType::makeError();
            return expr.resolvedType;
        }
        const StructDecl* st = stIt->second;
        for (auto& kv : init->fields) {
            AstraType valT = analyzeExpr(*kv.second);
            bool found = false;
            for (const auto& f : st->fields) {
                if (f.name == kv.first) {
                    found = true;
                    if (!valT.isError() && valT != f.resolvedType) {
                        diagnostics_.push_back({"error", kv.second->loc.line, kv.second->loc.column,
                                                "Struct field '" + f.name + "' expects '" +
                                                    f.resolvedType.toString() + "', got '" + valT.toString() + "'"});
                    }
                    break;
                }
            }
            if (!found) {
                diagnostics_.push_back({"error", kv.second->loc.line, kv.second->loc.column,
                                        "Struct '" + init->structName + "' has no field '" + kv.first + "'"});
            }
        }
        expr.resolvedType = AstraType::makeStruct(init->structName);
        return expr.resolvedType;
    }
    expr.resolvedType = AstraType::makeError();
    return expr.resolvedType;
}

}  // namespace astra
