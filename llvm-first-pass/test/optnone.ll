; clang -O0 產生的函式帶 optnone。因為 HelloWorld::isRequired() 回傳 true，
; pass 仍然要執行。把 isRequired() 拿掉，這個測試就會失敗。
; RUN: opt -load-pass-plugin %shlibdir/HelloWorld%shlibext -passes=hello-world -disable-output %s 2>&1 | FileCheck %s

; CHECK: Hello from: at_O0
define void @at_O0() #0 {
  ret void
}

attributes #0 = { noinline optnone }
