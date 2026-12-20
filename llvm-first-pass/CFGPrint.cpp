#include "llvm/IR/Function.h"
#include "llvm/IR/PassManager.h"
#include "llvm/IR/CFG.h"
#include "llvm/Passes/PassBuilder.h"
#include "llvm/Support/raw_ostream.h"

#if __has_include("llvm/Plugins/PassPlugin.h")
#include "llvm/Plugins/PassPlugin.h"
#else
#include "llvm/Passes/PassPlugin.h"
#endif

using namespace llvm;

namespace {

struct CFGPrint : PassInfoMixin<CFGPrint> {
  PreservedAnalyses run(Function &F, FunctionAnalysisManager &) {
    if (F.isDeclaration())
      return PreservedAnalyses::all();
    
    errs() << "Function: " << F.getName() << "\n";
    for (BasicBlock &BB : F) {
      errs() << "  ";
      if (BB.hasName())
        errs() << BB.getName();
      else
        BB.printAsOperand(errs(), false);
      errs() << ": preds=" << pred_size(&BB)
             << " succs=" << succ_size(&BB) << "\n";
    }

    return PreservedAnalyses::all();
  }

  static bool isRequired() { return true; }
};

} // namespace

extern "C" LLVM_ATTRIBUTE_WEAK PassPluginLibraryInfo llvmGetPassPluginInfo() {
  return {LLVM_PLUGIN_API_VERSION, "PrintCFG", LLVM_VERSION_STRING,
          [](PassBuilder &PB) {
            PB.registerPipelineParsingCallback(
                [](StringRef Name, FunctionPassManager &FPM,
                   ArrayRef<PassBuilder::PipelineElement>) {
                  if (Name == "cfg-print") {
                    FPM.addPass(CFGPrint());
                    return true;
                  }
                  return false;
                });
          }};
}
