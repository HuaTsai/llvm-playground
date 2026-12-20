# 主題 1 題目

每題的答案寫在「你的答案」下面。觀念題用自己的話寫，兩三句就夠；程式題把改好的程式碼和測試一起推上 GitHub，並在這裡寫你改了哪些檔案。

---

## 觀念題

### 1. PreservedAnalyses

`HelloWorld::run()` 回傳 `PreservedAnalyses::all()`。

- 為什麼這裡可以回傳 `all()`？
- 如果你的 pass 刪掉了一條指令，但沒有改動任何 basic block 或分支，應該回傳什麼？回傳錯了會發生什麼事？

**你的答案：**

- 不修改 IR 就回傳 `all()`。回傳型別由框架決定，而 `all()` 剛好就是一種 `PreservedAnalyses`。
- 不確定。我猜如果真的要修改 IR，函式簽章就需要改，因為不再是 Preserve 了？

**Claude 的回答：**

- 第一小題對：沒改 IR，所以先前算好的所有 analysis 結果都還有效。
- 第二小題：簽章不會變，回傳型別永遠是 `PreservedAnalyses`，變的是回傳的內容。它是一張「哪些 analysis 結果還能用」的清單。刪了指令但沒動 CFG 時，應該回傳：

  ```cpp
  PreservedAnalyses PA;
  PA.preserveSet<CFGAnalyses>(); // dominator tree、loop info 這類只看 CFG 的還有效
  return PA;
  ```

- 回傳錯的後果分兩個方向：
  - 改了 IR 卻回 `all()`：後面的 pass 會拿到過期的快取結果，可能指向已刪除的指令，造成當機，或靜靜產生錯誤的程式。
  - 沒改卻回 `none()`：只是多花時間重算。所以不確定時回 `none()` 是安全的。

### 2. optnone 與 isRequired

把 `HelloWorld.cpp` 裡的 `static bool isRequired() { return true; }` 拿掉，重編後跑 `ninja -C build check`。

- 哪個測試失敗？失敗訊息說了什麼？
- clang 為什麼在 `-O0` 時幫函式加上 `optnone`？
- LLVM 裡哪一類 pass 應該是 required？舉一個例子。

**你的答案：**

- `optnone.ll` 失敗，訊息如下：

  ```txt
  # .---command stderr------------
  # | FileCheck error: '<stdin>' is empty.
  # | FileCheck command line:  FileCheck .../llvm-playground/llvm-first-pass/test/optnone.ll
  # `-----------------------------
  # error: command failed with exit status: 2
  ```

- `-O0` 代表不想要優化，所以我猜所有函數都會被加上 `optnone` 標籤。
- 這題我不清楚。

**Claude 的回答：**

- 第一小題對：`'<stdin>' is empty` 正是 pass 被跳過、什麼都沒印的結果。拿掉 `isRequired()` 後，pass manager 遇到 `optnone` 函式就不執行這個 pass。
- 第二小題方向對，要補上的關鍵是：IR 本身不記錄「當初用什麼 `-O` 等級編的」。`-O0` 產生的 IR 之後可能再進最佳化 pipeline，例如 LTO 時和 `-O2` 的模組合併，或有人直接對它跑 `opt -O2`。`optnone` 把「不要最佳化我」的意圖寫在函式上帶著走（同時會加 `noinline`）。
- 第三小題：required 的是為了正確性、而不是為了最佳化而必須跑的 pass。例子：
  - `AlwaysInlinerPass`：`always_inline` 是語意要求，`-O0` 也得做。
  - `VerifierPass`：檢查 IR 是否合法。
  - 印 IR 或印分析結果的 printer pass。`HelloWorld` 屬於這一類。

### 3. mem2reg 之後少了什麼

對 `examples/demo.c` 產生的 `demo.ll` 分別跑：

```bash
opt -load-pass-plugin build/lib/HelloWorld.so -passes=hello-world -disable-output demo.ll
opt -load-pass-plugin build/lib/HelloWorld.so -passes='mem2reg,hello-world' -disable-output demo.ll
```

`sum_to` 的指令數會從 22 變成 10。

- 哪幾種指令消失了？又多出了哪一種？（用 `opt -passes=mem2reg -S demo.ll` 看前後的 IR）
- `sum_to` 的迴圈變數 `i` 和 `s` 在 mem2reg 之後變成什麼？這和你 SSA 筆記裡的哪個概念對應？
- basic block 數為什麼沒變？

**你的答案：**

- 兩份 IR 如下

  ```ll
  ; Function Attrs: noinline nounwind uwtable
  define dso_local i32 @sum_to(i32 noundef %0) #0 {
    %2 = alloca i32, align 4
    %3 = alloca i32, align 4
    %4 = alloca i32, align 4
    store i32 %0, ptr %2, align 4
    store i32 0, ptr %3, align 4
    store i32 1, ptr %4, align 4
    br label %5

  5:                                                ; preds = %13, %1
    %6 = load i32, ptr %4, align 4
    %7 = load i32, ptr %2, align 4
    %8 = icmp sle i32 %6, %7
    br i1 %8, label %9, label %16

  9:                                                ; preds = %5
    %10 = load i32, ptr %4, align 4
    %11 = load i32, ptr %3, align 4
    %12 = add nsw i32 %11, %10
    store i32 %12, ptr %3, align 4
    br label %13

  13:                                               ; preds = %9
    %14 = load i32, ptr %4, align 4
    %15 = add nsw i32 %14, 1
    store i32 %15, ptr %4, align 4
    br label %5, !llvm.loop !6

  16:                                               ; preds = %5
    %17 = load i32, ptr %3, align 4
    ret i32 %17
  }
  ```

  變成

  ```ll
  ; Function Attrs: noinline nounwind uwtable
  define dso_local i32 @sum_to(i32 noundef %0) #0 {
    br label %2

  2:                                                ; preds = %6, %1
    %.01 = phi i32 [ 0, %1 ], [ %5, %6 ]
    %.0 = phi i32 [ 1, %1 ], [ %7, %6 ]
    %3 = icmp sle i32 %.0, %0
    br i1 %3, label %4, label %8

  4:                                                ; preds = %2
    %5 = add nsw i32 %.01, %.0
    br label %6

  6:                                                ; preds = %4
    %7 = add nsw i32 %.0, 1
    br label %2, !llvm.loop !6

  8:                                                ; preds = %2
    ret i32 %.01
  }
  ```

  看起來 `alloca`、`load`、`store` 消失了，多了 `phi`。再根據這個 pass 的名稱，我覺得是原本全部要到記憶體儲存和載入的變數，改交給暫存器處理了，另外也用 SSA 改寫了整份 IR。

- 原始的 IR 不好看；SSA 之後的 IR 看起來 `%.01` 是 `s`，`%.0` 是 `i`。
- mem2reg 不包含對 CFG 的直接優化，所以 basic block 數不變。

**Claude 的回答：**

- 第一小題對，數字也對得上：少了 3 個 `alloca`、5 個 `store`、6 個 `load`，多了 2 個 `phi`，22 − 14 + 2 = 10。
- 第二小題的對應是正確的，題目要的概念名稱是 **φ 節點**：`i` 和 `s` 變成迴圈 header（`%2`）裡的兩個 `phi`。header 有兩個前驅，一個是進入迴圈（`%1`），一個是迴圈繞回來（`%6`），同一個變數從兩條路各帶一個值過來，所以需要 φ 來合併。
- 第三小題對。可以再補一句：φ 是插進既有的 block，mem2reg 不新增也不刪除 block 或分支，所以它可以宣告保留 `CFGAnalyses`，正好接回第 1 題。

### 4. 為什麼 plugin 不能混用

用 LLVM 18 編的 `HelloWorld.so` 載入 LLVM 23 的 `opt`，會出現：

```
undefined symbol: _ZN4llvm24DisableABIBreakingChecksE
```

- plugin 的 LLVM 符號在執行時從哪裡來？為什麼 `CMakeLists.txt` 不用連結 LLVM 函式庫？
- 這個錯誤告訴你什麼？為什麼 LLVM 不保證不同大版本之間的 C++ ABI 相容？

**你的答案：**

- shared library 之間的差異有可能自然產生。另外，照範例的標準寫法會寫 `LLVM_PLUGIN_API_VERSION` 和 `LLVM_VERSION_STRING`，也可能跟這兩個有關。
- 編譯器本身包含大量複雜的優化，需要保持版本完全一致才好。

**Claude 的回答：**

- 符號從哪來：從 `opt` 執行檔本身。`opt` 匯出了三萬多個動態符號（`nm -D --defined-only opt`），而 `HelloWorld.so` 裡的 LLVM 符號是未定義的（`nm -D --undefined-only`），`ldd` 也顯示它不依賴任何 libLLVM。`opt` 用 `dlopen` 載入 plugin 時，這些洞由 `opt` 自己補上。
- 為什麼不連結 LLVM：連了就會有兩份 LLVM 在同一個行程裡，全域狀態（例如命令列選項的註冊表）各有一份，會衝突或重複註冊。
- 這個錯誤在說什麼：這是 LLVM 故意埋的檢查。每個引入 LLVM 標頭的檔案都會參考 `EnableABIBreakingChecks` 或 `DisableABIBreakingChecks` 其中一個，取決於編譯設定。這份 `opt` 開了 assertions，只定義 `Enable` 版；Ubuntu 的 LLVM 18 套件是 `Disable` 版，所以找不到符號。兩邊設定不同時，類別的記憶體佈局可能不同，與其悄悄算錯，不如在載入時直接失敗。
- 為什麼不保證 ABI：LLVM 大量的類別和 inline 函式都寫在標頭裡，版本之間會自由增刪成員、改佈局。LLVM 明確選擇不承諾 C++ ABI 穩定，換取重構的自由。
- `LLVM_PLUGIN_API_VERSION` 是另一道比較粗的檢查，只管 plugin 入口那個結構的格式，不是這個錯誤的來源。

---

## 程式題

### 5. 依 opcode 統計指令

把 `HelloWorld` 的輸出擴充成：除了總指令數，也印出每種 opcode 的數量，例如：

```
Hello from: max
  number of arguments: 2
  basic blocks: 3, instructions: 4
    br: 1
    icmp: 1
    ret: 2
```

- 提示：`Instruction::getOpcodeName()`，用 `std::map` 讓輸出依名稱排序。
- 更新 `test/hello.ll` 的 `CHECK` 行讓測試通過。

**你改了哪些檔案：**

`HelloWorld.cpp`、`test/hello.ll` 兩個檔案都改好了。用迴圈走訪 `BB` 可以找到 instructions，再透過 `getOpcodeName()` 取得 `const char *` 的名稱。

連帶提問：實務上會不會有先執行完再更新 `CHECK` 的情況？這樣變成先看答案再改測試……

**Claude 的回答：**

這題還沒完成。`HelloWorld.cpp` 目前寫死只印 `br`、`icmp`、`ret`、`phi` 四種，和題目有三個落差：

- 其他 opcode 不會印。`loop.ll` 的 2 個 `add` 沒出現：印出的 4 + 1 + 1 + 2 = 8，總數卻是 10。
- 數量為 0 的也印了。`add` 函式會印 `br: 0`、`icmp: 0`，題目範例只列有出現的。
- 沒有依名稱排序，`phi` 排在 `ret` 後面。

把 `std::unordered_map` 換成 `std::map` 再走訪它，三個問題一次解決：

```cpp
std::map<StringRef, unsigned> Counts;
for (BasicBlock &BB : F)
  for (Instruction &I : BB)
    ++Counts[I.getOpcodeName()];

for (const auto &[Name, Count] : Counts)
  errs() << "    " << Name << ": " << Count << "\n";
```

`getOpcodeName()` 回傳的是靜態字串，用 `StringRef` 當 key 是安全的，不必轉成 `std::string`。記得補 `#include <map>`。改完後 `hello.ll` 和 `loop.ll` 的 `CHECK` 要跟著更新。

連帶提問：會，而且很常見。LLVM 有官方工具 `llvm/utils/update_test_checks.py`，它會跑 `RUN:` 行，再依實際輸出自動產生 `CHECK` 行，LLVM 裡大量測試的開頭都有 `NOTE: Assertions have been autogenerated by ...`。前提是人要審過結果：改 pass、重新產生、看 `git diff`，確認輸出的變化是預期的。這類測試的作用是鎖住目前的行為，之後有人改動時會被發現；行為本身對不對，仍然要靠讀 diff 的人判斷。

### 6. 寫一個有迴圈的測試

新增 `test/loop.ll`：手寫一個含迴圈的函式（至少一個 φ 節點），用 `CHECK` 驗證它的 basic block 數和 `phi` 的數量。

- 提示：可以先寫 C，用 `clang -O1 -S -emit-llvm` 產生 IR 再刪減。
- 用 `CHECK-LABEL:` 把每個函式的輸出分段。

**你改了哪些檔案：**

我加上了 `test/loop.ll`，並在 pass 裡加寫了印出 phi 數量的統計。

**Claude 的回答：**

通過。`CHECK-LABEL` 用 `Hello from: sum_to` 分段，`basic blocks: 5,` 的逗號和 `phi: 2{{$}}` 的行尾錨點可以避免比對到 `50`、`20` 這類數字。等第 5 題改成印出所有 opcode 之後，可以再加一行 `add: 2`。

### 7. 印出 CFG

新增一個 pass `cfg-print`（可以放在同一個 plugin 裡，也可以另開一個），對每個 basic block 印出它的名字、前驅數和後繼數：

```
Function: max
  entry: preds=0 succs=2
  then: preds=1 succs=0
  else: preds=1 succs=0
```

- 提示：`llvm/IR/CFG.h` 的 `predecessors(&BB)`、`successors(&BB)`。沒有名字的 block 用 `BB.printAsOperand(errs(), false)`。
- 這題是 CS 6120 第 5 課（dominator、natural loop）的前置準備。

**你改了哪些檔案：**

加上 `CFGPrint.cpp`，用 `loop.ll` 測試的輸出如下：

```txt
Function: sum_to
  %1: preds=0 succs=1
  %2: preds=2 succs=2
  %4: preds=1 succs=1
  %6: preds=1 succs=1
  %8: preds=1 succs=0
```

**Claude 的回答：**

功能通過。上面的輸出是正確的，拿 `hello.ll` 跑，`max` 的結果也和題目範例完全相同。`%2` 的 `preds=2` 就是第 3 題說的迴圈 header 有兩個前驅。

原本沒有 `cfg-print` 的測試，`CFGPrint` 壞掉不會被發現，所以由 Claude 補了 `test/cfg.ll`，涵蓋分支、迴圈、沒有名字的 block，以及只有宣告的函式。還剩兩個小地方：

- `CFGPrint.cpp` 註冊 callback 上方的註解還寫著 `hello-world`。
- plugin 名稱是 `"PrintCFG"`，和檔名、類別名 `CFGPrint` 不一致。

另外，`pred_size()` 每次呼叫都要走訪一遍 use list 來數，不是 O(1)。這裡每個 block 只呼叫一次，沒有問題，只是之後不要放在迴圈條件裡重複呼叫。

---

## 加分題

### 8. 讓 pass 自動跑在 -O2 裡

現在 `hello-world` 只有寫在 `-passes=` 裡才會跑。改用 `PB.registerVectorizerStartEPCallback`（或其他 extension point），讓 `opt -passes='default<O2>'` 也會執行它。

- 這些 extension point 是給誰用的？想一想 clang 的 `-fpass-plugin=` 。

**你的答案與改了哪些檔案：**

寫法是：

```cpp
PB.registerVectorizerStartEPCallback(
    [](FunctionPassManager &FPM, OptimizationLevel level) {
      if (level == OptimizationLevel::O2) {
        FPM.addPass(HelloWorld());
      }
    });
```

實測使用 `-passes='default<O2>'` 成功！

關於 extension point，我不確定你想問什麼。不過各個 pass 至少要能分類，想做 O2 優化就去跑一整組 pass，才不會一個一個指定 pass 寫到手軟。

**Claude 的回答：**

- 程式通過。`default<O2>` 會印，`default<O1>` 和 `default<O3>` 不會，符合 `if` 的寫法。題目只要求 O2，所以算對；拿掉 `if` 就是每個最佳化等級都跑。
- 值得記下的觀察：在 O2 pipeline 裡，`loop.ll` 的 `sum_to` 變成 3 個 block、15 條指令、1 個 `phi`，單獨跑 `-passes=hello-world` 則是 5、10、2。pass 看到的是被前面的最佳化改過的 IR。
- extension point 是給 plugin 作者用的，為的是 `clang -fpass-plugin=` 這種情境。用 clang 時沒有 `-passes=` 可以寫，pipeline 是 clang 依 `-O` 等級自己建的，plugin 唯一能把 pass 插進去的方法，就是事先在 extension point 掛 callback。
- 「一組 pass 打包起來，不用一個一個指定」說的是 `default<O2>` 這個預設 pipeline 本身。extension point 則是這條 pipeline 上預留的幾個插入位置，例如 vectorizer 之前、pipeline 最開頭、最佳化結束之後。
