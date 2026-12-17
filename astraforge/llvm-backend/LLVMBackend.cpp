#include "LLVMBackend.hpp"

#ifdef ASTRA_HAS_LLVM
#include <llvm/IR/LLVMContext.h>
#include <llvm/IR/LegacyPassManager.h>
#include <llvm/IR/Module.h>
#include <llvm/IRReader/IRReader.h>
#include <llvm/MC/TargetRegistry.h>
#include <llvm/Support/FileSystem.h>
#include <llvm/Support/SourceMgr.h>
#include <llvm/Support/TargetSelect.h>
#include <llvm/Target/TargetMachine.h>
#include <llvm/Target/TargetOptions.h>
#include <llvm/TargetParser/Host.h>
#endif

namespace astra::backend {

BackendResult LLVMBackend::compileIRToObject(const std::string& llvmIR,
                                             const std::string& objectOutPath,
                                             const TargetConfig& config) {
#ifdef ASTRA_HAS_LLVM
    llvm::InitializeAllTargetInfos();
    llvm::InitializeAllTargets();
    llvm::InitializeAllTargetMCs();
    llvm::InitializeAllAsmParsers();
    llvm::InitializeAllAsmPrinters();

    llvm::LLVMContext context;
    llvm::SMDiagnostic err;
    auto buf = llvm::MemoryBuffer::getMemBuffer(llvmIR, "astra_module");
    std::unique_ptr<llvm::Module> mod = llvm::parseIR(*buf, err, context);
    if (!mod) {
        return {false, "", "LLVM IR parse error: " + err.getMessage().str()};
    }

    std::string errorStr;
    const llvm::Target* target = llvm::TargetRegistry::lookupTarget(config.triple, errorStr);
    if (!target) {
        return {false, "", "LLVM Target lookup failed: " + errorStr};
    }

    llvm::TargetOptions opt;
    auto tm = std::unique_ptr<llvm::TargetMachine>(
        target->createTargetMachine(config.triple, config.cpu, "", opt, llvm::Reloc::PIC_));
    mod->setDataLayout(tm->createDataLayout());
    mod->setTargetTriple(config.triple);

    std::error_code ec;
    llvm::raw_fd_ostream dest(objectOutPath, ec, llvm::sys::fs::OF_None);
    if (ec) {
        return {false, "", "Could not open object output file: " + ec.message()};
    }

    llvm::legacy::PassManager pass;
    if (tm->addPassesToEmitFile(pass, dest, nullptr, llvm::CodeGenFileType::ObjectFile)) {
        return {false, "", "TargetMachine cannot emit object file for triple: " + config.triple};
    }
    pass.run(*mod);
    dest.flush();
    return {true, objectOutPath, ""};
#else
    (void)llvmIR;
    (void)objectOutPath;
    (void)config;
    return {false, "", "AFC was built without -DASTRA_USE_LLVM=ON; emit .ll and link via llc/clang."};
#endif
}

}  // namespace astra::backend
