; 不該折疊的情況：IR 要保持原樣。
; RUN: opt -load-pass-plugin %shlibdir/ConstFold%shlibext -passes=const-fold -S %s | FileCheck %s

; 有一個運算元不是常數
; CHECK-LABEL: define i32 @not_const(
; CHECK:         %x = add i32 %a, 3
define i32 @not_const(i32 %a) {
  %x = add i32 %a, 3
  ret i32 %x
}

; 除以 0 會折成 poison，這個 pass 刻意不處理
; CHECK-LABEL: define i32 @div_by_zero(
; CHECK:         %x = sdiv i32 1, 0
define i32 @div_by_zero() {
  %x = sdiv i32 1, 0
  ret i32 %x
}

; icmp 不是 BinaryOperator，目前不處理（exercises.md 第 5 題）
; CHECK-LABEL: define i1 @compare(
; CHECK:         %c = icmp slt i32 1, 2
define i1 @compare() {
  %c = icmp slt i32 1, 2
  ret i1 %c
}
