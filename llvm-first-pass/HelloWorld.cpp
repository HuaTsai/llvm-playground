//===- HelloWorld.cpp - 你的第一個新版 pass manager plugin ----------------===//
//
// 對每個函式印出：名稱、參數個數、basic block 數、指令數。
// 不修改 IR，所以回傳 PreservedAnalyses::all()。
//
// 用法：
//   opt -load-pass-plugin ./build/lib/HelloWorld.so \
//       -passes=hello-world -disable-output input.ll
//
// 已驗證：LLVM 18.1.3（Ubuntu 套件）與 LLVM 23.1.8（從原始碼建置）。
//===----------------------------------------------------------------------===//

#include "llvm/IR/Function.h"
#include "llvm/IR/PassManager.h"
#include "llvm/Passes/PassBuilder.h"
#include "llvm/Support/raw_ostream.h"

// LLVM 23 把 PassPlugin.h 從 llvm/Passes/ 搬到 llvm/Plugins/。
// 用 __has_include 讓同一份程式碼在新舊版本都能編。
#if __has_include("llvm/Plugins/PassPlugin.h")
#include "llvm/Plugins/PassPlugin.h"
#else
#include "llvm/Passes/PassPlugin.h"
#endif

using namespace llvm;

namespace {

struct HelloWorld : PassInfoMixin<HelloWorld> {
  PreservedAnalyses run(Function &F, FunctionAnalysisManager &) {
    // 宣告（沒有函式本體）就跳過，例如 declare i32 @printf(ptr, ...)
    if (F.isDeclaration())
      return PreservedAnalyses::all();

    unsigned NumInsts = 0;

    std::unordered_map<std::string, int> mp;
    for (BasicBlock &BB : F) {
      NumInsts += BB.size();
      for (Instruction &I : BB) {
        ++mp[std::string(I.getOpcodeName())];
      }
    }

    errs() << "Hello from: " << F.getName() << "\n";
    errs() << "  number of arguments: " << F.arg_size() << "\n";
    errs() << "  basic blocks: " << F.size()
           << ", instructions: " << NumInsts << "\n";
    errs() << "    br: " << mp["br"] << "\n"
           << "    icmp: " << mp["icmp"] << "\n"
           << "    ret: " << mp["ret"] << "\n"
           << "    phi: " << mp["phi"] << "\n";

    // 只讀不改，所有 analysis 結果都還有效。
    return PreservedAnalyses::all();
  }

  // 回傳 true：即使函式帶 optnone（clang -O0 預設會加）也照樣執行。
  // 不加的話，新版 pass manager 會靜靜跳過 optnone 函式，你會以為 pass 沒跑。
  static bool isRequired() { return true; }
};

} // namespace

// opt 用 -load-pass-plugin 載入 .so 時，會找這個 C 介面的進入點。
extern "C" LLVM_ATTRIBUTE_WEAK PassPluginLibraryInfo llvmGetPassPluginInfo() {
  return {LLVM_PLUGIN_API_VERSION, "HelloWorld", LLVM_VERSION_STRING,
          [](PassBuilder &PB) {
            // 讓 -passes=hello-world 認得這個名字
            PB.registerPipelineParsingCallback(
                [](StringRef Name, FunctionPassManager &FPM,
                   ArrayRef<PassBuilder::PipelineElement>) {
                  if (Name == "hello-world") {
                    FPM.addPass(HelloWorld());
                    return true;
                  }
                  return false;
                });
            PB.registerVectorizerStartEPCallback(
                [](FunctionPassManager &FPM, OptimizationLevel level) {
                  if (level == OptimizationLevel::O2) {
                    FPM.addPass(HelloWorld());
                  }
                });
          }};
}
