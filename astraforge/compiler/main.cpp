#include "ast/AST.hpp"
#include "codegen/AstraIRGen.hpp"
#include "codegen/CppBackend.hpp"
#include "codegen/LLVMIRGen.hpp"
#include "lexer/Lexer.hpp"
#include "optimizer/Optimizer.hpp"
#include "parser/Parser.hpp"
#include "semantic/SemanticAnalyzer.hpp"

#include <chrono>
#include <fstream>
#include <iostream>
#include <sstream>

namespace {

std::string jsonEscape(const std::string& s) {
    std::ostringstream out;
    for (unsigned char c : s) {
        switch (c) {
            case '"': out << "\\\""; break;
            case '\\': out << "\\\\"; break;
            case '\b': out << "\\b"; break;
            case '\f': out << "\\f"; break;
            case '\n': out << "\\n"; break;
            case '\r': out << "\\r"; break;
            case '\t': out << "\\t"; break;
            default:
                if (c < 0x20) {
                    char buf[8];
                    snprintf(buf, sizeof(buf), "\\u%04x", c);
                    out << buf;
                } else {
                    out << static_cast<char>(c);
                }
        }
    }
    return out.str();
}

void exprToJson(std::ostringstream& out, const astra::Expr& expr) {
    out << "{\"node\":\"" << expr.kindName() << "\",\"type\":\"" << jsonEscape(expr.resolvedType.toString())
        << "\",\"line\":" << expr.loc.line;
    if (const auto* i = dynamic_cast<const astra::IntLiteralExpr*>(&expr)) {
        out << ",\"value\":" << i->value;
    } else if (const auto* f = dynamic_cast<const astra::FloatLiteralExpr*>(&expr)) {
        out << ",\"value\":" << f->value;
    } else if (const auto* b = dynamic_cast<const astra::BoolLiteralExpr*>(&expr)) {
        out << ",\"value\":" << (b->value ? "true" : "false");
    } else if (const auto* s = dynamic_cast<const astra::StringLiteralExpr*>(&expr)) {
        out << ",\"value\":\"" << jsonEscape(s->value) << "\"";
    } else if (const auto* id = dynamic_cast<const astra::IdentExpr*>(&expr)) {
        out << ",\"name\":\"" << jsonEscape(id->name) << "\"";
    } else if (const auto* un = dynamic_cast<const astra::UnaryExpr*>(&expr)) {
        out << ",\"op\":\"" << jsonEscape(un->op) << "\",\"operand\":";
        exprToJson(out, *un->operand);
    } else if (const auto* bin = dynamic_cast<const astra::BinaryExpr*>(&expr)) {
        out << ",\"op\":\"" << jsonEscape(bin->op) << "\",\"left\":";
        exprToJson(out, *bin->left);
        out << ",\"right\":";
        exprToJson(out, *bin->right);
    } else if (const auto* call = dynamic_cast<const astra::CallExpr*>(&expr)) {
        out << ",\"callee\":\"" << jsonEscape(call->callee) << "\",\"args\":[";
        for (size_t idx = 0; idx < call->args.size(); ++idx) {
            if (idx > 0) out << ",";
            exprToJson(out, *call->args[idx]);
        }
        out << "]";
    } else if (const auto* acc = dynamic_cast<const astra::FieldAccessExpr*>(&expr)) {
        out << ",\"field\":\"" << jsonEscape(acc->field) << "\",\"object\":";
        exprToJson(out, *acc->object);
    } else if (const auto* init = dynamic_cast<const astra::StructInitExpr*>(&expr)) {
        out << ",\"structName\":\"" << jsonEscape(init->structName) << "\",\"fields\":[";
        for (size_t idx = 0; idx < init->fields.size(); ++idx) {
            if (idx > 0) out << ",";
            out << "{\"name\":\"" << jsonEscape(init->fields[idx].first) << "\",\"value\":";
            exprToJson(out, *init->fields[idx].second);
            out << "}";
        }
        out << "]";
    }
    out << "}";
}

void stmtToJson(std::ostringstream& out, const astra::Stmt& stmt) {
    out << "{\"node\":\"" << stmt.kindName() << "\",\"line\":" << stmt.loc.line;
    if (const auto* blk = dynamic_cast<const astra::BlockStmt*>(&stmt)) {
        out << ",\"statements\":[";
        for (size_t i = 0; i < blk->statements.size(); ++i) {
            if (i > 0) out << ",";
            stmtToJson(out, *blk->statements[i]);
        }
        out << "]";
    } else if (const auto* letS = dynamic_cast<const astra::LetStmt*>(&stmt)) {
        out << ",\"name\":\"" << jsonEscape(letS->name) << "\",\"type\":\""
            << jsonEscape(letS->resolvedType.toString()) << "\",\"initializer\":";
        exprToJson(out, *letS->initializer);
    } else if (const auto* assignS = dynamic_cast<const astra::AssignStmt*>(&stmt)) {
        out << ",\"target\":\"" << jsonEscape(assignS->targetName) << "\",\"value\":";
        exprToJson(out, *assignS->value);
    } else if (const auto* retS = dynamic_cast<const astra::ReturnStmt*>(&stmt)) {
        if (retS->value) {
            out << ",\"value\":";
            exprToJson(out, *retS->value);
        }
    } else if (const auto* ifS = dynamic_cast<const astra::IfStmt*>(&stmt)) {
        out << ",\"condition\":";
        exprToJson(out, *ifS->condition);
        out << ",\"then\":";
        stmtToJson(out, *ifS->thenBranch);
        if (ifS->elseBranch) {
            out << ",\"else\":";
            stmtToJson(out, *ifS->elseBranch);
        }
    } else if (const auto* whileS = dynamic_cast<const astra::WhileStmt*>(&stmt)) {
        out << ",\"condition\":";
        exprToJson(out, *whileS->condition);
        out << ",\"body\":";
        stmtToJson(out, *whileS->body);
    } else if (const auto* exprS = dynamic_cast<const astra::ExprStmt*>(&stmt)) {
        out << ",\"expr\":";
        exprToJson(out, *exprS->expr);
    }
    out << "}";
}

std::string programToJson(const astra::Program& prog) {
    std::ostringstream out;
    out << "{\"structs\":[";
    for (size_t i = 0; i < prog.structs.size(); ++i) {
        if (i > 0) out << ",";
        out << "{\"name\":\"" << jsonEscape(prog.structs[i].name) << "\",\"fields\":[";
        for (size_t j = 0; j < prog.structs[i].fields.size(); ++j) {
            if (j > 0) out << ",";
            out << "{\"name\":\"" << jsonEscape(prog.structs[i].fields[j].name) << "\",\"type\":\""
                << jsonEscape(prog.structs[i].fields[j].typeName) << "\"}";
        }
        out << "]}";
    }
    out << "],\"functions\":[";
    for (size_t i = 0; i < prog.functions.size(); ++i) {
        if (i > 0) out << ",";
        const auto& fn = prog.functions[i];
        out << "{\"name\":\"" << jsonEscape(fn.name) << "\",\"returnType\":\""
            << jsonEscape(fn.resolvedReturnType.toString()) << "\",\"params\":[";
        for (size_t j = 0; j < fn.params.size(); ++j) {
            if (j > 0) out << ",";
            out << "{\"name\":\"" << jsonEscape(fn.params[j].name) << "\",\"type\":\""
                << jsonEscape(fn.params[j].typeName) << "\"}";
        }
        out << "],\"body\":";
        if (fn.body) stmtToJson(out, *fn.body);
        else out << "null";
        out << "}";
    }
    out << "]}";
    return out.str();
}

}  // namespace

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cerr << "Arun-Atto-Lang Compiler (afc) v0.1.0\n"
                  << "Usage: afc <source.astra> [--emit-tokens] [--emit-ast] [--emit-astra-ir] "
                  << "[--emit-llvm] [--emit-cpp] [--emit-json] [--target <triple>] [-O0|-O1]\n";
        return 1;
    }

    std::string inputPath;
    bool emitTokens = false;
    bool emitAst = false;
    bool emitAstraIR = false;
    bool emitLLVM = false;
    bool emitCpp = false;
    bool emitJson = false;
    bool optimizeIR = true;
    std::string targetTriple = "x86_64-unknown-linux-gnu";

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--emit-tokens") emitTokens = true;
        else if (arg == "--emit-ast") emitAst = true;
        else if (arg == "--emit-astra-ir") emitAstraIR = true;
        else if (arg == "--emit-llvm") emitLLVM = true;
        else if (arg == "--emit-cpp") emitCpp = true;
        else if (arg == "--emit-json") emitJson = true;
        else if (arg == "-O0") optimizeIR = false;
        else if (arg == "-O1") optimizeIR = true;
        else if (arg == "--target" && i + 1 < argc) targetTriple = argv[++i];
        else if (arg == "--version") {
            std::cout << "afc (Arun-Atto-Lang Compiler) 0.1.0\n";
            return 0;
        } else if (arg[0] != '-') {
            inputPath = arg;
        }
    }

    if (inputPath.empty()) {
        std::cerr << "Error: No input .astra file specified.\n";
        return 1;
    }

    std::ifstream inFile(inputPath);
    if (!inFile.is_open()) {
        std::cerr << "Error: Could not open source file '" << inputPath << "'.\n";
        return 1;
    }
    std::ostringstream buffer;
    buffer << inFile.rdbuf();
    std::string source = buffer.str();

    using Clock = std::chrono::steady_clock;
    auto t0 = Clock::now();
    astra::Lexer lexer(source);
    auto tokens = lexer.tokenize();
    auto t1 = Clock::now();

    astra::Parser parser(tokens);
    auto program = parser.parseProgram();
    auto t2 = Clock::now();

    astra::SemanticAnalyzer semantic;
    bool semanticOk = false;
    if (lexer.diagnostics().empty() && !parser.hasErrors()) {
        semanticOk = semantic.analyze(program);
    }
    auto t3 = Clock::now();

    bool ok = lexer.diagnostics().empty() && !parser.hasErrors() && semanticOk;

    std::string irText;
    std::string optIrText;
    std::string llvmIrText;
    std::string cppCode;
    astra::OptimizationStats optStats;

    if (ok) {
        astra::AstraIRGenerator irGen;
        auto irMod = irGen.generate(program);
        irText = irMod.toString();

        if (optimizeIR) {
            astra::Optimizer opt;
            optStats = opt.optimize(irMod);
        } else {
            optStats.instructionsBefore = irMod.instructionCount();
            optStats.instructionsAfter = optStats.instructionsBefore;
        }
        optIrText = irMod.toString();

        astra::LLVMIRGenerator llvmGen;
        llvmIrText = llvmGen.generate(irMod, targetTriple);

        astra::CppBackend cppBackend;
        cppCode = cppBackend.generate(program);
    }
    auto t4 = Clock::now();

    auto us = [](auto start, auto end) {
        return std::chrono::duration_cast<std::chrono::microseconds>(end - start).count();
    };

    if (emitJson) {
        std::cout << "{";
        std::cout << "\"success\":" << (ok ? "true" : "false") << ",";
        std::cout << "\"targetTriple\":\"" << jsonEscape(targetTriple) << "\",";
        std::cout << "\"timingsUs\":{"
                  << "\"lexer\":" << us(t0, t1) << ","
                  << "\"parser\":" << us(t1, t2) << ","
                  << "\"semantic\":" << us(t2, t3) << ","
                  << "\"codegen\":" << us(t3, t4) << ","
                  << "\"total\":" << us(t0, t4) << "},";

        std::cout << "\"diagnostics\":[";
        bool firstDiag = true;
        for (const auto& d : lexer.diagnostics()) {
            if (!firstDiag) std::cout << ",";
            firstDiag = false;
            std::cout << "{\"stage\":\"lexer\",\"severity\":\"error\",\"line\":" << d.line
                      << ",\"column\":" << d.column << ",\"message\":\"" << jsonEscape(d.message) << "\"}";
        }
        for (const auto& d : parser.diagnostics()) {
            if (!firstDiag) std::cout << ",";
            firstDiag = false;
            std::cout << "{\"stage\":\"parser\",\"severity\":\"error\",\"line\":" << d.line
                      << ",\"column\":" << d.column << ",\"message\":\"" << jsonEscape(d.message) << "\"}";
        }
        for (const auto& d : semantic.diagnostics()) {
            if (!firstDiag) std::cout << ",";
            firstDiag = false;
            std::cout << "{\"stage\":\"semantic\",\"severity\":\"" << d.severity << "\",\"line\":" << d.line
                      << ",\"column\":" << d.column << ",\"message\":\"" << jsonEscape(d.message) << "\"}";
        }
        std::cout << "],";

        std::cout << "\"tokens\":[";
        for (size_t i = 0; i < tokens.size(); ++i) {
            if (i > 0) std::cout << ",";
            std::cout << "{\"kind\":\"" << astra::tokenKindName(tokens[i].kind) << "\",\"lexeme\":\""
                      << jsonEscape(tokens[i].lexeme) << "\",\"line\":" << tokens[i].loc.line
                      << ",\"column\":" << tokens[i].loc.column << "}";
        }
        std::cout << "],";

        std::cout << "\"ast\":" << programToJson(program) << ",";
        std::cout << "\"astraIR\":\"" << jsonEscape(optIrText) << "\",";
        std::cout << "\"unoptimizedAstraIR\":\"" << jsonEscape(irText) << "\",";
        std::cout << "\"optimization\":{"
                  << "\"enabled\":" << (optimizeIR ? "true" : "false") << ","
                  << "\"instructionsBefore\":" << optStats.instructionsBefore << ","
                  << "\"instructionsAfter\":" << optStats.instructionsAfter << ","
                  << "\"constantsFolded\":" << optStats.constantsFolded << ","
                  << "\"deadInstructionsRemoved\":" << optStats.deadInstructionsRemoved << "},";
        std::cout << "\"llvmIR\":\"" << jsonEscape(llvmIrText) << "\",";
        std::cout << "\"cppSource\":\"" << jsonEscape(cppCode) << "\"";
        std::cout << "}\n";
        return ok ? 0 : 2;
    }

    if (!ok) {
        for (const auto& d : lexer.diagnostics())
            std::cerr << inputPath << ":" << d.line << ":" << d.column << ": error [lexer]: " << d.message << "\n";
        for (const auto& d : parser.diagnostics())
            std::cerr << inputPath << ":" << d.line << ":" << d.column << ": error [parser]: " << d.message << "\n";
        for (const auto& d : semantic.diagnostics())
            std::cerr << inputPath << ":" << d.line << ":" << d.column << ": " << d.severity
                      << " [semantic]: " << d.message << "\n";
        return 2;
    }

    if (emitTokens) {
        for (const auto& tok : tokens) {
            std::cout << tok.loc.line << ":" << tok.loc.column << "\t" << astra::tokenKindName(tok.kind) << "\t"
                      << tok.lexeme << "\n";
        }
    } else if (emitAst) {
        std::cout << programToJson(program) << "\n";
    } else if (emitAstraIR) {
        std::cout << optIrText << "\n";
    } else if (emitCpp) {
        std::cout << cppCode << "\n";
    } else if (emitLLVM || true) {
        std::cout << llvmIrText << "\n";
    }

    return 0;
}
