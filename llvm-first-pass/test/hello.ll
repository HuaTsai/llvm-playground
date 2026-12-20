; 基本測試：每個有本體的函式都要印一次，宣告要跳過。
; RUN: opt -load-pass-plugin %shlibdir/HelloWorld%shlibext -passes=hello-world -disable-output %s 2>&1 | FileCheck %s

; CHECK:      Hello from: add
; CHECK-NEXT:   number of arguments: 2
; CHECK-NEXT:   basic blocks: 1, instructions: 2
; CHECK-NEXT:     br: 0
; CHECK-NEXT:     icmp: 0
; CHECK-NEXT:     ret: 1
define i32 @add(i32 %a, i32 %b) {
entry:
  %sum = add i32 %a, %b
  ret i32 %sum
}

; CHECK:      Hello from: max
; CHECK-NEXT:   number of arguments: 2
; CHECK-NEXT:   basic blocks: 3, instructions: 4
; CHECK-NEXT:     br: 1
; CHECK-NEXT:     icmp: 1
; CHECK-NEXT:     ret: 2
define i32 @max(i32 %a, i32 %b) {
entry:
  %cmp = icmp sgt i32 %a, %b
  br i1 %cmp, label %then, label %else
then:
  ret i32 %a
else:
  ret i32 %b
}

; 只有宣告，不應該出現在輸出裡
; CHECK-NOT: Hello from: puts
declare i32 @puts(ptr)
