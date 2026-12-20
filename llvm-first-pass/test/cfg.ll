; cfg-print：每個 basic block 印出名字、前驅數（preds）和後繼數（succs）。
; RUN: opt -load-pass-plugin %shlibdir/CFGPrint%shlibext -passes=cfg-print -disable-output %s 2>&1 | FileCheck %s

; 分支：entry 分成兩條路，各自 ret，沒有再合流。
; CHECK-LABEL: Function: max{{$}}
; CHECK-NEXT:    entry: preds=0 succs=2{{$}}
; CHECK-NEXT:    then: preds=1 succs=0{{$}}
; CHECK-NEXT:    else: preds=1 succs=0{{$}}
define i32 @max(i32 %a, i32 %b) {
entry:
  %cmp = icmp sgt i32 %a, %b
  br i1 %cmp, label %then, label %else
then:
  ret i32 %a
else:
  ret i32 %b
}

; 迴圈：header 有兩個前驅，entry（進入迴圈）和 body（繞回來的 back edge）。
; CHECK-LABEL: Function: count{{$}}
; CHECK-NEXT:    entry: preds=0 succs=1{{$}}
; CHECK-NEXT:    header: preds=2 succs=2{{$}}
; CHECK-NEXT:    body: preds=1 succs=1{{$}}
; CHECK-NEXT:    exit: preds=1 succs=0{{$}}
define i32 @count(i32 %n) {
entry:
  br label %header
header:
  %i = phi i32 [ 0, %entry ], [ %next, %body ]
  %cmp = icmp slt i32 %i, %n
  br i1 %cmp, label %body, label %exit
body:
  %next = add i32 %i, 1
  br label %header
exit:
  ret i32 %i
}

; 沒有名字的 block 要印成 %編號，不能印成空字串。
; 沒有參數時，entry block 的編號是 %0。
; CHECK-LABEL: Function: unnamed{{$}}
; CHECK-NEXT:    %0: preds=0 succs=0{{$}}
define void @unnamed() {
  ret void
}

; 只有宣告，不應該出現在輸出裡。
; CHECK-NOT: Function: puts
declare i32 @puts(ptr)
