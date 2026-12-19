# 主題 1 題目

每題的答案寫在「你的答案」下面。觀念題用自己的話寫，兩三句就夠；程式題把改好的程式碼和測試一起推上 GitHub，並在這裡寫你改了哪些檔案。

---

## 觀念題

### 1. PreservedAnalyses

`HelloWorld::run()` 回傳 `PreservedAnalyses::all()`。

- 為什麼這裡可以回傳 `all()`？
- 如果你的 pass 刪掉了一條指令，但沒有改動任何 basic block 或分支，應該回傳什麼？回傳錯了會發生什麼事？

**你的答案：**



### 2. optnone 與 isRequired

把 `HelloWorld.cpp` 裡的 `static bool isRequired() { return true; }` 拿掉，重編後跑 `ninja -C build check`。

- 哪個測試失敗？失敗訊息說了什麼？
- clang 為什麼在 `-O0` 時幫函式加上 `optnone`？
- LLVM 裡哪一類 pass 應該是 required？舉一個例子。

**你的答案：**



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



### 4. 為什麼 plugin 不能混用

用 LLVM 18 編的 `HelloWorld.so` 載入 LLVM 23 的 `opt`，會出現：

```
undefined symbol: _ZN4llvm24DisableABIBreakingChecksE
```

- plugin 的 LLVM 符號在執行時從哪裡來？為什麼 `CMakeLists.txt` 不用連結 LLVM 函式庫？
- 這個錯誤告訴你什麼？為什麼 LLVM 不保證不同大版本之間的 C++ ABI 相容？

**你的答案：**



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



### 6. 寫一個有迴圈的測試

新增 `test/loop.ll`：手寫一個含迴圈的函式（至少一個 φ 節點），用 `CHECK` 驗證它的 basic block 數和 `phi` 的數量。

- 提示：可以先寫 C，用 `clang -O1 -S -emit-llvm` 產生 IR 再刪減。
- 用 `CHECK-LABEL:` 把每個函式的輸出分段。

**你改了哪些檔案：**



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



---

## 加分題

### 8. 讓 pass 自動跑在 -O2 裡

現在 `hello-world` 只有寫在 `-passes=` 裡才會跑。改用 `PB.registerVectorizerStartEPCallback`（或其他 extension point），讓 `opt -passes='default<O2>'` 也會執行它。

- 這些 extension point 是給誰用的？想一想 clang 的 `-fpass-plugin=` 。

**你的答案與改了哪些檔案：**


