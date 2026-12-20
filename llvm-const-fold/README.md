# 主題 2：常數折疊，第一個會修改 IR 的 pass

**驗收標準**：`const-fold` 能把常數運算折成結果、改過的 IR 通過 verifier，`ninja -C build check` 全部通過，`exercises.md` 每題都有答案。

主題 1 的 pass 只讀 IR。這個主題開始動手改 IR：把 `add i32 2, 3` 換成 `5`。改 IR 有三件事一定要做對：怎麼安全地刪指令、怎麼讓使用者改用新的值、改完之後要宣告哪些分析結果還有效。

## 這個主題你會學到

- `replaceAllUsesWith`（RAUW）和 `eraseFromParent`：換掉一個值、刪掉一條指令的標準兩步
- `make_early_inc_range`：一邊走訪一邊刪除時，迭代器怎麼不失效
- 改了 IR 之後的 `PreservedAnalyses`：主題 1 第 1 題的實際用法
- `ConstantFoldBinaryOpOperands`：LLVM 內建的常數運算，包含溢位繞回和除以 0 的處理
- 測試「改完的 IR 長什麼樣」：`-S` 輸出、`CHECK-LABEL`、`CHECK-NOT`
- assertions 版本才有的除錯工具：`-debug-only=` 和 `-stats`

## 時間規劃（約 6 小時，分 5 次）

| 次 | 內容 | 時間 |
| --- | --- | --- |
| 1 | CS 6120 第 3 課：DCE 那段跳過，看 local value numbering（LVN），順便複習 GVN | 1.5 小時 |
| 2 | CS 6120 第 4 課影片快轉；讀第 1、2 節，跑起 `const-fold` | 1 小時 |
| 3 | 讀第 3、4 節，用 `-debug-only` 和 `-stats` 看 pass 做了什麼 | 1 小時 |
| 4 | 做 `exercises.md` 第 1 到 4 題（觀念題） | 1 小時 |
| 5 | 做 `exercises.md` 第 5 到 7 題（寫程式），推上 GitHub | 1.5–2 小時 |

主題 1 的第 5 題（印出所有 opcode）如果還沒改完，建議在第 2 次之前先補完，它和這個主題用的是同一套走訪指令的寫法。

## 1. 跑起來

```bash
# 在 repo 根目錄
ninja -C build
cat > fold.ll <<'IR'
define i32 @f() {
  %a = add i32 2, 3
  %b = mul i32 %a, 4
  ret i32 %b
}
IR
~/dev/llvm-project/build/bin/opt -load-pass-plugin build/lib/ConstFold.so \
  -passes=const-fold -S fold.ll
```

輸出：

```llvm
define i32 @f() {
  ret i32 20
}
```

`-S` 讓 `opt` 輸出文字格式的 IR。主題 1 用 `-disable-output` 是因為只想看 pass 印的訊息；這次要看的是 pass 改完的 IR 本身。

## 2. 程式怎麼寫

核心只有幾行（完整檔案在 `ConstFold.cpp`）：

```cpp
for (Instruction &I : make_early_inc_range(BB)) {
  auto *BO = dyn_cast<BinaryOperator>(&I);
  ...
  Constant *Result = ConstantFoldBinaryOpOperands(BO->getOpcode(), LHS, RHS, DL);
  if (!Result || !isa<ConstantInt>(Result))
    continue;
  BO->replaceAllUsesWith(Result);
  BO->eraseFromParent();
}
```

1. **`dyn_cast<BinaryOperator>`**：只處理 `add`、`sub`、`mul`、`shl`、`sdiv` 這類二元運算。`dyn_cast` 型別不符時回傳 `nullptr`，是 LLVM 自己的 RTTI，所以 plugin 關掉 C++ RTTI 也能用。
2. **`ConstantFoldBinaryOpOperands`**：不要自己寫 `L + R`。LLVM 的整數有位元寬度，`i8` 的 200 + 100 要繞回成 44，除以 0 要變成 poison，這些規則都在這個函式裡。
3. **RAUW 再刪除**：先讓所有用到 `%a` 的地方改用常數，`%a` 就沒有使用者了，再把它刪掉。順序反過來，會留下指向已刪除指令的懸空使用者。
4. **`make_early_inc_range`**：一般的 range-for 在刪掉目前這條指令後，會從已刪除的節點找下一條，直接當掉。它先把迭代器移到下一條，再把目前這條交給迴圈本體。
5. **連鎖折疊**：`%b = mul i32 %a, 4` 在 `%a` 被換成 5 之後，運算元就變成兩個常數，所以同一輪就能接著折。

改過 IR 之後的回傳值：

```cpp
PreservedAnalyses PA;
PA.preserveSet<CFGAnalyses>();
return PA;
```

只刪了指令、沒動 basic block 和分支，所以 dominator tree 這類只看 CFG 的分析還有效。沒有任何改動時回傳 `all()`。

## 3. 測試改過的 IR

`test/` 有三個檔：

- `fold.ll`：會被折疊的情況：單一指令、連鎖、跨 basic block、`i8` 溢位繞回。
- `no-fold.ll`：不該折疊的情況：運算元不是常數、除以 0、`icmp`。
- `verify.ll`：改完的 IR 要通過 verifier；沒有東西可折時，輸出要和輸入一模一樣（用 `diff` 比對）。

寫「改完的 IR」測試有三個重點：

- **每個函式都用 `CHECK-LABEL: define ... @名稱(`**：輸出切成一段一段，某個函式出錯時，FileCheck 會指出是哪一個。
- **用 `CHECK-NOT` 確認東西不見了**：`CHECK-NOT: add` 放在 `CHECK-LABEL` 和 `CHECK: ret` 之間，代表這段範圍內不能出現 `add`。
- **確認測試真的會失敗**：把 RUN 行的 `-passes=const-fold` 拿掉跑一次，`fold.ll` 應該失敗。一個怎樣都會過的測試沒有用。

## 4. assertions 版本才有的工具

你的 `opt` 是開 assertions 建的，所以 `LLVM_DEBUG` 和 `STATISTIC` 都有作用：

```bash
opt -load-pass-plugin build/lib/ConstFold.so -passes=const-fold \
    -disable-output -debug-only=const-fold -stats llvm-const-fold/test/fold.ll
```

```
const-fold:   %a = add i32 2, 3  =>  i32 5
const-fold:   %b = mul i32 5, 4  =>  i32 20
...
7 const-fold - Number of binary operators folded
```

- `-debug-only=const-fold` 只印 `DEBUG_TYPE` 等於 `const-fold` 的 `LLVM_DEBUG` 輸出。LLVM 內建的 pass 也一樣，例如 `-debug-only=sccp`。
- `-stats` 印出所有 `STATISTIC` 計數器。
- `i8 200` 印成 `-56`：`ConstantInt` 不記錄有沒有號，印出時一律當有號數。`add` 本身不分有號無號，結果一樣是 44。

## 5. 和 LLVM 內建 pass 的關係

這個 pass 是 LLVM 裡好幾個 pass 共有的一小塊：

- `instsimplify`：做這件事，還會化簡 `x + 0`、`x * 1` 這類，而且會把除以 0 折成 poison。
- `sccp`：你筆記裡的樂觀常數傳播，能穿過 φ 和分支。`exercises.md` 第 4 題會比較兩者。
- `early-cse`：同一個運算算兩次時只留一次，和 CS 6120 第 3 課的 LVN 是同一類想法。

## 參考

- [CS 6120 自學版](https://cs.cornell.edu/courses/cs6120/2025fa/self-guided)：第 3 課 Local Analysis & Optimization、第 4 課 Data Flow
- [LLVM: Writing an LLVM Pass](https://llvm.org/docs/WritingAnLLVMNewPMPass.html)
