# 主題 1：跑起第一個 LLVM pass

**驗收標準**：用自己從原始碼建的 `opt` 載入自己寫的 pass，`ninja -C build check` 全部通過，`exercises.md` 每題都有答案。

## 這個主題你會學到

- 新版 pass manager（New PM）的 pass 長什麼樣子：`PassInfoMixin`、`run()`、`PreservedAnalyses`
- out-of-tree plugin：不改 LLVM 原始碼，編成 `.so`，用 `opt -load-pass-plugin` 載入
- LLVM 的測試方式：lit + FileCheck，看懂 LLVM、MLIR、Triton 的測試都靠它
- 為什麼 plugin 一定要和 `opt` 用同一份 LLVM 編

## 時間規劃（約 6 小時，分 5 次）

| 次 | 內容 | 時間 |
| --- | --- | --- |
| 1 | 建好 LLVM `opt`（已完成就跳過），讀第 2、3 節，跑起 `HelloWorld` | 1–1.5 小時 |
| 2 | 讀第 4 節，跑 `ninja -C build check`，故意改壞一個 `CHECK` 看失敗訊息 | 1 小時 |
| 3 | CS 6120 第 1、2 課（影片可 1.5 倍速），裝好 Bril 工具 | 1.5 小時 |
| 4 | 做 `exercises.md` 第 1 到 4 題（觀念題） | 1 小時 |
| 5 | 做 `exercises.md` 第 5 到 7 題（寫程式），推上 GitHub | 1.5 小時 |

## 1. 從原始碼建 LLVM opt

只建 `opt` 和測試工具。在 4 核心、15 GB RAM 的 Linux 上約 14 分鐘，原始碼加 build 約 4 GB。

```bash
sudo apt install git cmake ninja-build clang lld ccache python3-pip
pip install lit

git clone --depth 1 --branch llvmorg-23.1.8 \
  https://github.com/llvm/llvm-project.git ~/dev/llvm-project
cd ~/dev/llvm-project
cmake -G Ninja -S llvm -B build \
  -DCMAKE_BUILD_TYPE=Release \
  -DLLVM_ENABLE_ASSERTIONS=ON \
  -DLLVM_TARGETS_TO_BUILD="X86;NVPTX" \
  -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ \
  -DLLVM_USE_LINKER=lld \
  -DLLVM_CCACHE_BUILD=ON \
  -DLLVM_PARALLEL_LINK_JOBS=1 \
  -DLLVM_INCLUDE_BENCHMARKS=OFF \
  -DLLVM_INCLUDE_EXAMPLES=OFF \
  -DLLVM_INCLUDE_DOCS=OFF \
  -DLLVM_ENABLE_BINDINGS=OFF
ninja -C build opt FileCheck not count
```

| 選項 | 為什麼 |
| --- | --- |
| `--depth 1 --branch llvmorg-23.1.8` | 只抓一個 release 的快照，不抓完整歷史 |
| `Release` + `LLVM_ENABLE_ASSERTIONS=ON` | 寫 pass 的標準設定：跑得快，用錯 API 時直接 assert，而不是悄悄產生壞掉的 IR |
| `LLVM_TARGETS_TO_BUILD="X86;NVPTX"` | 預設會建二十幾個後端，只留 CPU 和之後 Triton 要用的 NVPTX |
| 不設 `LLVM_ENABLE_PROJECTS` | 不建 clang，省下好幾倍時間；產生 `.ll` 用系統的 clang 就夠 |
| `LLVM_USE_LINKER=lld` | 連結比 GNU ld 快很多，也更省記憶體 |
| `LLVM_CCACHE_BUILD=ON` | 刪掉 build 目錄重建，14 分鐘會變成約 30 秒 |
| `LLVM_PARALLEL_LINK_JOBS=1` | 一次只連結一個執行檔，避免記憶體不夠被 OOM 殺掉 |
| `ninja ... opt FileCheck not count` | 只建這四個 target，不建全部 |

建好之後 `build/bin/opt --version` 應該顯示 `Optimized build with assertions`。不需要 `ninja install`：`-DLLVM_DIR` 直接指到 `build/lib/cmake/llvm` 就能用。

## 2. HelloWorld pass

`HelloWorld.cpp` 對每個有本體的函式印出名稱、參數數、basic block 數、指令數，不修改 IR。三個關鍵點：

1. **`PassInfoMixin` + `run()`**：New PM 的 pass 不用繼承 `FunctionPass`，只要有 `run(Function&, FunctionAnalysisManager&)` 並回傳 `PreservedAnalyses`。回傳值告訴 pass manager 哪些 analysis 結果還能用。
2. **`llvmGetPassPluginInfo()`**：`opt` 載入 `.so` 後找這個函式，在 callback 裡向 `PassBuilder` 註冊名字 `hello-world`。clang 的 `-fpass-plugin=` 也是用同一個進入點。
3. **`isRequired()`**：`clang -O0` 產生的函式都帶 `optnone`，pass manager 會跳過「非必要」的 pass。拿掉這行，對 `clang -O0` 的輸出跑 pass，一行都不會印。

plugin 不連結任何 LLVM 函式庫，所有 LLVM 符號在執行時由 `opt` 提供。所以換了 `opt` 就要重編 plugin。

## 3. 跑起來

```bash
# 在 repo 根目錄
cmake -G Ninja -S . -B build -DLLVM_DIR=$HOME/dev/llvm-project/build/lib/cmake/llvm -DCMAKE_CXX_COMPILER=clang++
ninja -C build

clang -O0 -Xclang -disable-O0-optnone -S -emit-llvm llvm-first-pass/examples/demo.c -o demo.ll
~/dev/llvm-project/build/bin/opt -load-pass-plugin build/lib/HelloWorld.so \
  -passes=hello-world -disable-output demo.ll
```

在 LLVM 23.1.8 上的輸出：

```
Hello from: square
  number of arguments: 1
  basic blocks: 1, instructions: 6
Hello from: sum_to
  number of arguments: 1
  basic blocks: 5, instructions: 22
Hello from: main
  number of arguments: 0
  basic blocks: 1, instructions: 6
```

- `-disable-output`：只跑 pass，不輸出 bitcode。要看修改後的 IR 就換成 `-S -o out.ll`。
- `-disable-O0-optnone`：讓 `-O0` 的 IR 不帶 `optnone`，之後接 `mem2reg` 等標準 pass 才不會被跳過。

## 4. lit + FileCheck

`test/` 裡每個 `.ll` 都有一行 `RUN:` 和數行 `CHECK:`。lit 執行 `RUN:` 指令，FileCheck 比對輸出：

```llvm
; RUN: opt -load-pass-plugin %shlibdir/HelloWorld%shlibext -passes=hello-world -disable-output %s 2>&1 | FileCheck %s
; CHECK:      Hello from: add
; CHECK-NEXT:   number of arguments: 2
```

- `%s` 是這個測試檔本身，`%shlibdir`、`%shlibext` 由最上層的 `lit.cfg.py` 代換成 `build/lib` 和 `.so`。
- `CHECK:` 在上一個匹配之後的某處出現；`CHECK-NEXT:` 一定在下一行；`CHECK-NOT:` 在兩個匹配之間不能出現；`CHECK-LABEL:` 把輸出切段，錯誤訊息比較好讀。
- `optnone.ll` 是反向檢查：拿掉 `isRequired()` 它就會失敗。
- `unknown-pass.ll` 用 `not` 反轉結束碼：沒載入 plugin 時 `opt` 應該報錯。

跑單一測試看細節：`lit -av build/llvm-first-pass/test/hello.ll`。

## 5. 新版 LLVM 才會遇到的坑

- `llvm/Passes/PassPlugin.h` 在 LLVM 23 搬到 `llvm/Plugins/PassPlugin.h`。網路上的舊教學會編不過，程式裡用 `__has_include` 讓兩邊都能編。
- lit 23 遇到 `ShTest(True)`（external shell）會直接報錯，要寫 `ShTest(execute_external=False)`。
- 沒給 `-DLLVM_DIR` 時，CMake 會抓到系統的舊版 LLVM，而且不會報錯。

## 6. CS 6120 第 1 到 7 課怎麼看

依據 2026 年 10 月到 11 月的編譯器筆記，以及 12/20 確認的進度（已學 IR 概觀、SSA 概念、dominance frontier、資料流分析、DCE、常數傳播、GVN；還沒學 LVN）：

| 課 | 內容 | 建議 |
| --- | --- | --- |
| 1 Welcome & Overview | 課程介紹、實驗評估的陷阱 | 照看 |
| 2 Representing Programs | CFG、basic block、Bril | 影片快轉；Bril 工具一定要裝 |
| 3 Local Analysis & Optimization | simple DCE、local value numbering | DCE 跳過；LVN 要看，順便複習 GVN |
| 4 Data Flow | 資料流框架與實作作業 | 影片快轉；作業照做 |
| 5 Global Analysis | dominator、natural loop | dominator 快轉；natural loop 要看 |
| 6 Static Single Assignment | 建 SSA（φ 插入、renaming）、出 SSA | φ 插入快轉（用的就是 dominance frontier）；renaming 那段要看 |
| 7 LLVM | LLVM 介紹、寫 LLVM pass | 完整看；本主題就是它的作業 |

本主題只需要看完第 1、2 課；第 3、4 課在主題 2，第 5 到 7 課在之後的主題。

## 參考

- [CS 6120 自學版](https://cs.cornell.edu/courses/cs6120/2025fa/self-guided)
- [LLVM: Writing an LLVM Pass](https://llvm.org/docs/WritingAnLLVMNewPMPass.html)
