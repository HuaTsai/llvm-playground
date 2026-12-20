//===- ConstFold.cpp - 第一個會修改 IR 的 pass：常數折疊 -----------------===//
//
// 把「兩個運算元都是整數常數」的二元運算換成計算結果，例如
//   %x = add i32 2, 3   →  所有用到 %x 的地方直接改用 5，再刪掉 %x
//
// 用法：
//   opt -load-pass-plugin ./build/lib/ConstFold.so -passes=const-fold -S in.ll
//
// 在 assertions 版本的 opt 上，可以加 -debug-only=const-fold 看每一步，
// 或加 -stats 看總共折疊了幾條指令。
//===----------------------------------------------------------------------===//

#include "llvm/ADT/STLExtras.h"
#include "llvm/ADT/Statistic.h"
#include "llvm/Analysis/ConstantFolding.h"
#include "llvm/IR/Constants.h"
#include "llvm/IR/Function.h"
#include "llvm/IR/InstrTypes.h"
#include "llvm/IR/Module.h"
#include "llvm/IR/PassManager.h"
#include "llvm/Passes/PassBuilder.h"
#include "llvm/Support/Debug.h"
#include "llvm/Support/raw_ostream.h"

#if __has_include("llvm/Plugins/PassPlugin.h")
#include "llvm/Plugins/PassPlugin.h"
#else
#include "llvm/Passes/PassPlugin.h"
#endif

using namespace llvm;

// -debug-only=const-fold 和 -stats 用的名字
#define DEBUG_TYPE "const-fold"
STATISTIC(NumFolded, "Number of binary operators folded");

namespace {

struct ConstFold : PassInfoMixin<ConstFold> {
  PreservedAnalyses run(Function &F, FunctionAnalysisManager &) {
    const DataLayout &DL = F.getParent()->getDataLayout();
    bool Changed = false;

    for (BasicBlock &BB : F) {
      // 走訪時會刪除目前這條指令，所以要用 make_early_inc_range：
      // 它先把迭代器移到下一條，再把目前這條交給迴圈本體。
      for (Instruction &I : make_early_inc_range(BB)) {
        auto *BO = dyn_cast<BinaryOperator>(&I);
        if (!BO)
          continue;

        auto *LHS = dyn_cast<ConstantInt>(BO->getOperand(0));
        auto *RHS = dyn_cast<ConstantInt>(BO->getOperand(1));
        if (!LHS || !RHS)
          continue;

        Constant *Result =
            ConstantFoldBinaryOpOperands(BO->getOpcode(), LHS, RHS, DL);
        // 只接受「算得出一個整數」的結果。例如除以 0 會折成 poison，
        // 這裡刻意不處理，留給 exercises.md 的第 2 題討論。
        if (!Result || !isa<ConstantInt>(Result))
          continue;

        LLVM_DEBUG(dbgs() << "const-fold: " << *BO << "  =>  " << *Result
                          << "\n");

        // 先把所有使用者改指到常數，再刪掉這條已經沒人用的指令。
        // 同一個 block 後面的指令還沒走訪到，所以 a = 2 + 3; b = a * 4
        // 這種連鎖也會在同一輪被折完。
        BO->replaceAllUsesWith(Result);
        BO->eraseFromParent();
        ++NumFolded;
        Changed = true;
      }
    }

    if (!Changed)
      return PreservedAnalyses::all();

    // 只刪了指令，沒有新增或刪除 basic block、也沒改分支，
    // 所以只看 CFG 的分析（dominator tree、loop info…）仍然有效。
    PreservedAnalyses PA;
    PA.preserveSet<CFGAnalyses>();
    return PA;
  }
};

} // namespace

extern "C" LLVM_ATTRIBUTE_WEAK PassPluginLibraryInfo llvmGetPassPluginInfo() {
  return {LLVM_PLUGIN_API_VERSION, "ConstFold", LLVM_VERSION_STRING,
          [](PassBuilder &PB) {
            PB.registerPipelineParsingCallback(
                [](StringRef Name, FunctionPassManager &FPM,
                   ArrayRef<PassBuilder::PipelineElement>) {
                  if (Name == "const-fold") {
                    FPM.addPass(ConstFold());
                    return true;
                  }
                  return false;
                });
          }};
}
