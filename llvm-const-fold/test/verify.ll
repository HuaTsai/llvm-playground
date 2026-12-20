; 改過的 IR 一定要通過 verifier；沒有東西可折時，pass 不應該改任何東西。
; RUN: opt -load-pass-plugin %shlibdir/ConstFold%shlibext -passes=const-fold,verify -S %s | FileCheck %s
; RUN: opt -passes=verify -S %s > %t.orig
; RUN: opt -load-pass-plugin %shlibdir/ConstFold%shlibext -passes=const-fold -S %s > %t.after
; RUN: diff %t.orig %t.after

; CHECK-LABEL: define i32 @nothing_to_fold(
; CHECK:         %x = mul i32 %a, %b
define i32 @nothing_to_fold(i32 %a, i32 %b) {
  %x = mul i32 %a, %b
  ret i32 %x
}
