#include "CppBackend.hpp"
#include <sstream>

namespace astra {

namespace {
std::string cppType(const AstraType& t) {
    switch (t.kind) {
        case TypeKind::Int: return "int64_t";
        case TypeKind::Float: return "double";
        case TypeKind::Bool: return "bool";
        case TypeKind::String: return "std::string";
        case TypeKind::Void: return "void";
        case TypeKind::Struct: return "astra_struct_" + t.name;
        default: return "int64_t";
    }
}

std::string escapeCppString(const std::string& s) {
    std::ostringstream out;
    out << "\"";
    for (char c : s) {
        if (c == '"') out << "\\\"";
        else if (c == '\\') out << "\\\\";
        else if (c == '\n') out << "\\n";
        else if (c == '\t') out << "\\t";
        else if (c == '\r') out << "\\r";
        else out << c;
    }
    out << "\"";
    return out.str();
}

void emitExpr(std::ostringstream& out, const Expr& expr) {
    if (const auto* i = dynamic_cast<const IntLiteralExpr*>(&expr)) {
        out << i->value << "LL";
    } else if (const auto* f = dynamic_cast<const FloatLiteralExpr*>(&expr)) {
        out << f->value;
    } else if (const auto* b = dynamic_cast<const BoolLiteralExpr*>(&expr)) {
        out << (b->value ? "true" : "false");
    } else if (const auto* s = dynamic_cast<const StringLiteralExpr*>(&expr)) {
        out << "std::string(" << escapeCppString(s->value) << ")";
    } else if (const auto* id = dynamic_cast<const IdentExpr*>(&expr)) {
        out << "v_" << id->name;
    } else if (const auto* un = dynamic_cast<const UnaryExpr*>(&expr)) {
        out << "(" << un->op;
        emitExpr(out, *un->operand);
        out << ")";
    } else if (const auto* bin = dynamic_cast<const BinaryExpr*>(&expr)) {
        out << "(";
        emitExpr(out, *bin->left);
        out << " " << bin->op << " ";
        emitExpr(out, *bin->right);
        out << ")";
    } else if (const auto* call = dynamic_cast<const CallExpr*>(&expr)) {
        if (call->callee == "print") {
            out << "astra_print(";
        } else {
            out << "fn_" << call->callee << "(";
        }
        for (size_t i = 0; i < call->args.size(); ++i) {
            if (i > 0) out << ", ";
            emitExpr(out, *call->args[i]);
        }
        out << ")";
    } else if (const auto* acc = dynamic_cast<const FieldAccessExpr*>(&expr)) {
        emitExpr(out, *acc->object);
        out << "." << acc->field;
    } else if (const auto* init = dynamic_cast<const StructInitExpr*>(&expr)) {
        out << "astra_struct_" << init->structName << "{";
        for (size_t i = 0; i < init->fields.size(); ++i) {
            if (i > 0) out << ", ";
            out << "." << init->fields[i].first << " = ";
            emitExpr(out, *init->fields[i].second);
        }
        out << "}";
    }
}

void emitStmt(std::ostringstream& out, const Stmt& stmt, int indent) {
    std::string pad(static_cast<size_t>(indent * 2), ' ');
    if (const auto* blk = dynamic_cast<const BlockStmt*>(&stmt)) {
        out << pad << "{\n";
        for (const auto& s : blk->statements) emitStmt(out, *s, indent + 1);
        out << pad << "}\n";
    } else if (const auto* letS = dynamic_cast<const LetStmt*>(&stmt)) {
        out << pad << (letS->isConst ? "const " : "") << cppType(letS->resolvedType) << " v_" << letS->name << " = ";
        emitExpr(out, *letS->initializer);
        out << ";\n";
    } else if (const auto* assignS = dynamic_cast<const AssignStmt*>(&stmt)) {
        out << pad << "v_" << assignS->targetName;
        if (!assignS->fieldName.empty()) out << "." << assignS->fieldName;
        out << " = ";
        emitExpr(out, *assignS->value);
        out << ";\n";
    } else if (const auto* retS = dynamic_cast<const ReturnStmt*>(&stmt)) {
        out << pad << "return";
        if (retS->value) {
            out << " ";
            emitExpr(out, *retS->value);
        }
        out << ";\n";
    } else if (const auto* ifS = dynamic_cast<const IfStmt*>(&stmt)) {
        out << pad << "if (";
        emitExpr(out, *ifS->condition);
        out << ") {\n";
        for (const auto& s : ifS->thenBranch->statements) emitStmt(out, *s, indent + 1);
        out << pad << "}";
        if (ifS->elseBranch) {
            out << " else {\n";
            for (const auto& s : ifS->elseBranch->statements) emitStmt(out, *s, indent + 1);
            out << pad << "}";
        }
        out << "\n";
    } else if (const auto* whileS = dynamic_cast<const WhileStmt*>(&stmt)) {
        out << pad << "while (";
        emitExpr(out, *whileS->condition);
        out << ") {\n";
        for (const auto& s : whileS->body->statements) emitStmt(out, *s, indent + 1);
        out << pad << "}\n";
    } else if (const auto* exprS = dynamic_cast<const ExprStmt*>(&stmt)) {
        out << pad;
        emitExpr(out, *exprS->expr);
        out << ";\n";
    }
}
}  // namespace

std::string CppBackend::generate(const Program& program) const {
    std::ostringstream out;
    out << "#include <cstdint>\n#include <iostream>\n#include <string>\n\n";
    out << "inline void astra_print_val(int64_t v) { std::cout << v; }\n";
    out << "inline void astra_print_val(double v) { std::cout << v; }\n";
    out << "inline void astra_print_val(bool v) { std::cout << (v ? \"true\" : \"false\"); }\n";
    out << "inline void astra_print_val(const std::string& v) { std::cout << v; }\n";
    out << "template <typename... Args>\n";
    out << "inline void astra_print(const Args&... args) {\n";
    out << "  size_t idx = 0;\n";
    out << "  ((std::cout << (idx++ > 0 ? \" \" : \"\"), astra_print_val(args)), ...);\n";
    out << "  std::cout << \"\\n\";\n";
    out << "}\n\n";

    for (const auto& st : program.structs) {
        out << "struct astra_struct_" << st.name << " {\n";
        for (const auto& fld : st.fields) {
            out << "  " << cppType(fld.resolvedType) << " " << fld.name << "{};\n";
        }
        out << "};\n\n";
    }

    for (const auto& fn : program.functions) {
        std::string fnName = (fn.name == "main") ? "astra_entry_main" : ("fn_" + fn.name);
        out << cppType(fn.resolvedReturnType) << " " << fnName << "(";
        for (size_t i = 0; i < fn.params.size(); ++i) {
            if (i > 0) out << ", ";
            out << cppType(fn.params[i].resolvedType) << " v_" << fn.params[i].name;
        }
        out << ");\n";
    }
    out << "\n";

    for (const auto& fn : program.functions) {
        std::string fnName = (fn.name == "main") ? "astra_entry_main" : ("fn_" + fn.name);
        out << cppType(fn.resolvedReturnType) << " " << fnName << "(";
        for (size_t i = 0; i < fn.params.size(); ++i) {
            if (i > 0) out << ", ";
            out << cppType(fn.params[i].resolvedType) << " v_" << fn.params[i].name;
        }
        out << ") {\n";
        if (fn.body) {
            for (const auto& s : fn.body->statements) emitStmt(out, *s, 1);
        }
        out << "}\n\n";
    }

    out << "int main() {\n  return static_cast<int>(astra_entry_main());\n}\n";
    return out.str();
}

}  // namespace astra
