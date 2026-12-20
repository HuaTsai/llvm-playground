# 主題 2 題目

每題的答案寫在「你的答案」下面。觀念題用自己的話寫，兩三句就夠；程式題把改好的程式碼和測試一起推上 GitHub，並在這裡寫你改了哪些檔案。

---

## 觀念題

### 1. make_early_inc_range

把 `ConstFold.cpp` 裡的 `make_early_inc_range(BB)` 改成 `BB`，重編後跑 `ninja -C build check`。

- 發生了什麼事？錯誤訊息的哪一行告訴你是哪個 pass、哪個函式出事？
- 為什麼一般的 range-for 在這裡會出錯？
- 如果不想用 `make_early_inc_range`，還有什麼寫法？（提示：先收集、後刪除）

**你的答案：**



### 2. 除以 0

`no-fold.ll` 裡的 `sdiv i32 1, 0` 沒有被折疊。

- 先跑 `opt -passes=instsimplify -S llvm-const-fold/test/no-fold.ll`，看 LLVM 內建的 pass 把它變成什麼。
- 這個值是什麼意思？為什麼 LLVM 可以這樣折，而不是保留原本的除法？
- 這個 pass 用 `isa<ConstantInt>(Result)` 擋掉了這種情況。如果拿掉這個檢查，`no-fold.ll` 的哪一行會失敗？

**你的答案：**



### 3. 回傳值

`ConstFold::run()` 有改 IR 時回傳 `preserveSet<CFGAnalyses>()`。

- 如果改成回傳 `PreservedAnalyses::all()`，`ninja -C build check` 會失敗嗎？為什麼測試抓不到這個錯？
- 什麼樣的 pipeline 才可能因為這個錯而出問題？舉一個在 `const-fold` 後面、會用到被它改掉的分析結果的情況。

**你的答案：**



### 4. 和 SCCP 比較

把下面存成 `sccp.ll`，分別跑 `-passes=const-fold` 和 `-passes=sccp`：

```llvm
define i32 @merge(i1 %c) {
entry:
  br i1 %c, label %a, label %b
a:
  br label %m
b:
  br label %m
m:
  %p = phi i32 [ 3, %a ], [ 3, %b ]
  %r = add i32 %p, 4
  ret i32 %r
}

define i32 @loop(i32 %n) {
entry:
  br label %header
header:
  %i2 = phi i32 [ 0, %entry ], [ %i3, %body ]
  %k = phi i32 [ 0, %entry ], [ %k1, %body ]
  %cmp = icmp slt i32 %k, %n
  br i1 %cmp, label %body, label %exit
body:
  %i3 = mul i32 %i2, 5
  %k1 = add i32 %k, 1
  br label %header
exit:
  ret i32 %i2
}
```

- 兩個 pass 的結果各是什麼？
- `const-fold` 為什麼兩個函式都折不動？
- `@loop` 的 `%i2` 和你編譯器筆記裡「樂觀假設」那一題是同一個例子。用 lattice 的 ⊤、常數、⊥ 說明 SCCP 為什麼能得到 0，而 `%k` 卻得不到常數。

**你的答案：**



---

## 程式題

### 5. 折疊比較指令

`icmp` 不是 `BinaryOperator`，所以 `no-fold.ll` 的 `icmp slt i32 1, 2` 沒被折。把 `ICmpInst` 也折起來：

- 提示：`dyn_cast<ICmpInst>`、`getPredicate()`、`ConstantFoldCompareInstOperands`。
- 結果是 `i1` 的 `true` 或 `false`，它也是 `ConstantInt`。
- 把 `no-fold.ll` 裡的 `@compare` 移到 `fold.ll`，改成檢查 `ret i1 true`；再加一個結果是 `false` 的例子。

**你改了哪些檔案：**



### 6. 接上 simplifycfg

比較指令折完之後，`br i1 true, label %a, label %b` 這種分支就變成「一定走 `%a`」。寫一個測試 `test/branch.ll`：

- 函式裡有 `icmp` 兩個常數、再用結果做 `br`。
- RUN 行用 `-passes='const-fold,simplifycfg'`，檢查走不到的那個 block 被刪掉了。
- 在答案裡說明：為什麼刪 block 這件事交給 `simplifycfg`，而不是在 `const-fold` 裡順便做？（提示：想一想第 3 題的回傳值）

**你改了哪些檔案：**



### 7. Local value numbering

CS 6120 第 3 課的 LVN，在 LLVM 的 SSA 上可以寫得很短。新增一個 pass `lvn`（新資料夾 `llvm-lvn/`，或放在同一個 plugin 裡）：在同一個 basic block 裡，如果兩條 `BinaryOperator` 的 opcode 和兩個運算元都一樣，第二條改用第一條的結果，再刪掉第二條。

```llvm
; 改之前
%x = add i32 %a, %b
%y = add i32 %a, %b
%z = mul i32 %x, %y

; 改之後
%x = add i32 %a, %b
%z = mul i32 %x, %x
```

- 提示：每個 block 開一個 `DenseMap`，key 是 `(opcode, 運算元 0, 運算元 1)`，value 是第一次出現的那條指令。
- 測試至少涵蓋：重複的運算被刪、不同 block 的相同運算不刪、運算元順序不同時（`add %a, %b` 和 `add %b, %a`）目前的行為。
- 在 SSA 上，為什麼不用像課堂上那樣處理「變數被重新賦值」的情況？

**你的答案與改了哪些檔案：**



---

## 加分題

### 8. 交換律與 EarlyCSE

- 讓第 7 題的 `lvn` 認得 `add %a, %b` 和 `add %b, %a` 是同一個值。提示：`Instruction::isCommutative()`，把兩個運算元排序後再當 key。
- 拿同一份測試跑 `-passes=early-cse`，看 LLVM 內建的版本結果和你的一不一樣。`early-cse` 比你的 `lvn` 多做了什麼？（看它的輸出，或讀 `llvm/lib/Transforms/Scalar/EarlyCSE.cpp` 的檔頭說明）

**你的答案與改了哪些檔案：**


