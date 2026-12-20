; RUN: opt -load-pass-plugin %shlibdir/HelloWorld%shlibext -passes=hello-world -disable-output %s 2>&1 | FileCheck %s

; CHECK-LABEL: Hello from: sum_to
; CHECK:       basic blocks: 5,
; CHECK:       phi: 2{{$}}
define dso_local i32 @sum_to(i32 noundef %0) {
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
  br label %2

8:                                                ; preds = %2
  ret i32 %.01
}