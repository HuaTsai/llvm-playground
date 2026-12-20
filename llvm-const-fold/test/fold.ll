; 會被折疊的情況：輸出整份 IR（-S），用 FileCheck 檢查改完的樣子。
; RUN: opt -load-pass-plugin %shlibdir/ConstFold%shlibext -passes=const-fold -S %s | FileCheck %s

; 單一指令：add 2, 3 → 5
; CHECK-LABEL: define i32 @single(
; CHECK-NOT:     add
; CHECK:         ret i32 5
define i32 @single() {
  %x = add i32 2, 3
  ret i32 %x
}

; 連鎖：每折完一條，下一條的運算元就變成常數
; ((2 + 3) * 4 - 6) << 1 = 28
; CHECK-LABEL: define i32 @chain(
; CHECK-NOT:     {{add|mul|sub|shl}}
; CHECK:         ret i32 28
define i32 @chain() {
  %a = add i32 2, 3
  %b = mul i32 %a, 4
  %c = sub i32 %b, 6
  %d = shl i32 %c, 1
  ret i32 %d
}

; 跨 basic block：結果在後面的 block 被使用
; CHECK-LABEL: define i32 @across_blocks(
; CHECK:       next:
; CHECK-NEXT:    ret i32 42
define i32 @across_blocks() {
entry:
  %a = mul i32 6, 7
  br label %next
next:
  ret i32 %a
}

; 溢位照 LLVM 的語意繞回：i8 的 200 + 100 = 300 mod 256 = 44
; CHECK-LABEL: define i8 @wrap(
; CHECK:         ret i8 44
define i8 @wrap() {
  %x = add i8 200, 100
  ret i8 %x
}
