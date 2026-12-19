; 沒載入 plugin 時，opt 不認得 hello-world，應該報錯（用 not 反轉結束碼）。
; RUN: not opt -passes=hello-world -disable-output %s 2>&1 | FileCheck %s
; CHECK: unknown pass name 'hello-world'

define void @f() {
  ret void
}
