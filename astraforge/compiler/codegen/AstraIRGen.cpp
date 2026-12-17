#include "AstraIRGen.hpp"
#include <sstream>

namespace astra {

std::string AstraIRGenerator::newTemp() {
    return "%t" + std::to_string(tempCounter_++);
}

std::string AstraIRGenerator::newLabel(const std::string& prefix) {
    return prefix + "_" + std::to_string(labelCounter_++);
}

void AstraIRGenerator::emit(const IRInstr& instr) {
    if (currentFn_ && currentBlockIdx_ < currentFn_->blocks.size()) {
        currentFn_->blocks[currentBlockIdx_].instructions.push_back(instr);
    }
}

void AstraIRGenerator::switchBlock(const std::string& label) {
    currentFn_->blocks.push_back({label, {}});
    currentBlockIdx_ = currentFn_->blocks.size() - 1;
}

IRModule AstraIRGenerator::generate(const Program& program) {
    IRModule mod;
    for (const auto& fn : program.functions) {
        genFunction(fn);
        mod.functions.push_back(std::move(*currentFn_));
        delete currentFn_;
        currentFn_ = nullptr;
    }
    return mod;
}

void AstraIRGenerator::genFunction(const FunctionDecl& fn) {
    currentFn_ = new IRFunction();
    currentFn_->name = fn.name;
    currentFn_->returnType = fn.resolvedReturnType;
    tempCounter_ = 0;
    labelCounter_ = 0;
    varSlots_.clear();

    for (const auto& p : fn.params) {
        currentFn_->params.push_back({p.name, p.resolvedType});
    }

    switchBlock("entry");
    for (const auto& p : fn.params) {
        std::string slot = "%" + p.name + ".addr";
        emit({IROp::Alloca, slot, p.resolvedType, {}});
        emit({IROp::Store, "", p.resolvedType, {"%" + p.name, slot}});
        varSlots_[p.name] = {slot, p.resolvedType};
    }

    if (fn.body) {
        genBlock(*fn.body);
    }

    if (fn.resolvedReturnType == AstraType::makeVoid()) {
        auto& ins = currentFn_->blocks[currentBlockIdx_].instructions;
        if (ins.empty() || ins.back().op != IROp::Ret) {
            emit({IROp::Ret, "", AstraType::makeVoid(), {}});
        }
    }
}

void AstraIRGenerator::genBlock(const BlockStmt& block) {
    for (const auto& stmt : block.statements) {
        genStmt(*stmt);
    }
}

void AstraIRGenerator::genStmt(const Stmt& stmt) {
    if (const auto* letS = dynamic_cast<const LetStmt*>(&stmt)) {
        std::string val = genExpr(*letS->initializer);
        std::string slot = "%" + letS->name + ".addr";
        emit({IROp::Alloca, slot, letS->resolvedType, {}});
        emit({IROp::Store, "", letS->resolvedType, {val, slot}});
        varSlots_[letS->name] = {slot, letS->resolvedType};
        return;
    }
    if (const auto* assignS = dynamic_cast<const AssignStmt*>(&stmt)) {
        std::string val = genExpr(*assignS->value);
        auto it = varSlots_.find(assignS->targetName);
        if (it != varSlots_.end()) {
            emit({IROp::Store, "", it->second.second, {val, it->second.first}});
        }
        return;
    }
    if (const auto* retS = dynamic_cast<const ReturnStmt*>(&stmt)) {
        if (retS->value) {
            std::string val = genExpr(*retS->value);
            emit({IROp::Ret, "", retS->value->resolvedType, {val}});
        } else {
            emit({IROp::Ret, "", AstraType::makeVoid(), {}});
        }
        return;
    }
    if (const auto* ifS = dynamic_cast<const IfStmt*>(&stmt)) {
        std::string cond = genExpr(*ifS->condition);
        std::string thenLbl = newLabel("then");
        std::string elseLbl = ifS->elseBranch ? newLabel("else") : "";
        std::string endLbl = newLabel("endif");

        emit({IROp::Branch, "", AstraType::makeVoid(), {cond}, thenLbl,
              ifS->elseBranch ? elseLbl : endLbl});

        switchBlock(thenLbl);
        if (ifS->thenBranch) genBlock(*ifS->thenBranch);
        emit({IROp::Jump, "", AstraType::makeVoid(), {}, endLbl, ""});

        if (ifS->elseBranch) {
            switchBlock(elseLbl);
            genBlock(*ifS->elseBranch);
            emit({IROp::Jump, "", AstraType::makeVoid(), {}, endLbl, ""});
        }
        switchBlock(endLbl);
        return;
    }
    if (const auto* whileS = dynamic_cast<const WhileStmt*>(&stmt)) {
        std::string condLbl = newLabel("while_cond");
        std::string bodyLbl = newLabel("while_body");
        std::string endLbl = newLabel("while_end");

        emit({IROp::Jump, "", AstraType::makeVoid(), {}, condLbl, ""});
        switchBlock(condLbl);
        std::string cond = genExpr(*whileS->condition);
        emit({IROp::Branch, "", AstraType::makeVoid(), {cond}, bodyLbl, endLbl});

        switchBlock(bodyLbl);
        if (whileS->body) genBlock(*whileS->body);
        emit({IROp::Jump, "", AstraType::makeVoid(), {}, condLbl, ""});

        switchBlock(endLbl);
        return;
    }
    if (const auto* blockS = dynamic_cast<const BlockStmt*>(&stmt)) {
        genBlock(*blockS);
        return;
    }
    if (const auto* exprS = dynamic_cast<const ExprStmt*>(&stmt)) {
        genExpr(*exprS->expr);
        return;
    }
}

std::string AstraIRGenerator::genExpr(const Expr& expr) {
    if (const auto* i = dynamic_cast<const IntLiteralExpr*>(&expr)) {
        std::string dst = newTemp();
        emit({IROp::ConstInt, dst, AstraType::makeInt(), {std::to_string(i->value)}});
        return dst;
    }
    if (const auto* f = dynamic_cast<const FloatLiteralExpr*>(&expr)) {
        std::string dst = newTemp();
        std::ostringstream ss;
        ss << f->value;
        emit({IROp::ConstFloat, dst, AstraType::makeFloat(), {ss.str()}});
        return dst;
    }
    if (const auto* b = dynamic_cast<const BoolLiteralExpr*>(&expr)) {
        std::string dst = newTemp();
        emit({IROp::ConstBool, dst, AstraType::makeBool(), {b->value ? "true" : "false"}});
        return dst;
    }
    if (const auto* s = dynamic_cast<const StringLiteralExpr*>(&expr)) {
        std::string dst = newTemp();
        emit({IROp::ConstStr, dst, AstraType::makeString(), {s->value}});
        return dst;
    }
    if (const auto* id = dynamic_cast<const IdentExpr*>(&expr)) {
        auto it = varSlots_.find(id->name);
        if (it != varSlots_.end()) {
            std::string dst = newTemp();
            emit({IROp::Load, dst, it->second.second, {it->second.first}});
            return dst;
        }
        return "%" + id->name;
    }
    if (const auto* un = dynamic_cast<const UnaryExpr*>(&expr)) {
        std::string op = genExpr(*un->operand);
        std::string dst = newTemp();
        emit({un->op == "-" ? IROp::Neg : IROp::Not, dst, un->resolvedType, {op}});
        return dst;
    }
    if (const auto* bin = dynamic_cast<const BinaryExpr*>(&expr)) {
        std::string lhs = genExpr(*bin->left);
        std::string rhs = genExpr(*bin->right);
        std::string dst = newTemp();
        IROp op = IROp::Add;
        if (bin->op == "+") op = IROp::Add;
        else if (bin->op == "-") op = IROp::Sub;
        else if (bin->op == "*") op = IROp::Mul;
        else if (bin->op == "/") op = IROp::Div;
        else if (bin->op == "%") op = IROp::Mod;
        else if (bin->op == "==") op = IROp::CmpEq;
        else if (bin->op == "!=") op = IROp::CmpNe;
        else if (bin->op == "<") op = IROp::CmpLt;
        else if (bin->op == "<=") op = IROp::CmpLe;
        else if (bin->op == ">") op = IROp::CmpGt;
        else if (bin->op == ">=") op = IROp::CmpGe;
        else if (bin->op == "&&") op = IROp::And;
        else if (bin->op == "||") op = IROp::Or;
        emit({op, dst, bin->resolvedType, {lhs, rhs}});
        return dst;
    }
    if (const auto* call = dynamic_cast<const CallExpr*>(&expr)) {
        std::vector<std::string> argVals;
        if (call->callee == "print") {
            for (const auto& a : call->args) {
                argVals.push_back(genExpr(*a) + ":" + a->resolvedType.toString());
            }
            emit({IROp::Print, "", AstraType::makeVoid(), std::move(argVals)});
            return "";
        }
        argVals.push_back(call->callee);
        for (const auto& a : call->args) {
            argVals.push_back(genExpr(*a));
        }
        std::string dst = (call->resolvedType == AstraType::makeVoid()) ? "" : newTemp();
        emit({IROp::Call, dst, call->resolvedType, std::move(argVals)});
        return dst;
    }
    if (const auto* acc = dynamic_cast<const FieldAccessExpr*>(&expr)) {
        std::string base = genExpr(*acc->object);
        return base + "." + acc->field;
    }
    return "%undef";
}

}  // namespace astra
