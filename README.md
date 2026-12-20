# LLVM Playground

GPU 編譯器學習路線（LLVM → MLIR → Triton）的 LLVM 實作練習。每個主題一個資料夾，裡面有說明、可以跑的程式碼、lit 測試，以及要回答的題目。

## 進度

| 主題 | 資料夾 | 狀態 |
| --- | --- | --- |
| 1. 跑起第一個 LLVM pass | [`llvm-first-pass/`](llvm-first-pass/) | 完成（第 5 題待補） |
| 2. 常數折疊：第一個會修改 IR 的 pass | [`llvm-const-fold/`](llvm-const-fold/) | 進行中 |

## 環境

- LLVM 23.1.8，從原始碼建置（Release + assertions，只建 X86 和 NVPTX target）
- CMake 3.20 以上、Ninja、clang、lit

建置 LLVM 本身的步驟見 [`llvm-first-pass/README.md`](llvm-first-pass/README.md#1-從原始碼建-llvm-opt)。

## 建置與測試

```bash
cmake -G Ninja -S . -B build \
  -DLLVM_DIR=$HOME/dev/llvm-project/build/lib/cmake/llvm \
  -DCMAKE_CXX_COMPILER=clang++
ninja -C build          # 所有 pass 的 .so 都在 build/lib/
ninja -C build check    # 一次跑完所有 lit 測試
```

`LLVM_DIR` 換成你自己 LLVM build 目錄下的 `lib/cmake/llvm`。configure 時請確認輸出的 `Using LLVM` 那行是 23.x：沒給 `LLVM_DIR` 時，CMake 會安靜地抓到系統上的舊版 LLVM。

## 目錄結構

```
llvm-playground/
  CMakeLists.txt            # 只有這裡 find_package(LLVM)，再 add_subdirectory 各主題
  cmake/AddPassPlugin.cmake # add_pass_plugin()：所有 pass 共用的建置設定
  lit.cfg.py                # lit 設定：%shlibdir、%shlibext 代換
  lit.site.cfg.py.in        # CMake 填入路徑後產生 build/lit.site.cfg.py
  llvm-first-pass/
    README.md               # 說明、學習重點、時間規劃
    exercises.md            # 題目，答案直接寫在題目下面
    HelloWorld.cpp
    CMakeLists.txt          # 只有一行 add_pass_plugin(...)
    test/*.ll
  llvm-const-fold/          # 主題 2，結構相同
```

新增主題：建資料夾，在最上層 `CMakeLists.txt` 加一行 `add_subdirectory`，資料夾裡的 `CMakeLists.txt` 寫 `add_pass_plugin(<名稱> <檔案>.cpp)`。

## VS Code

`build/compile_commands.json` 會自動產生。裝 clangd 擴充並開這個資料夾，就能正確找到 LLVM 標頭；用微軟 C/C++ 擴充的話，在 `.vscode/c_cpp_properties.json` 設 `"compileCommands": "${workspaceFolder}/build/compile_commands.json"`。

## 學習方式

1. 讀該主題的 `README.md`，照時間規劃做。
2. 在 `exercises.md` 每題下面寫答案，推上 GitHub。
3. 寫完後請 Claude 批改，並產生下一個主題。

## 參考

- [CS 6120: Advanced Compilers 自學版](https://cs.cornell.edu/courses/cs6120/2025fa/self-guided)（Cornell）
- [LLVM: Writing an LLVM Pass](https://llvm.org/docs/WritingAnLLVMNewPMPass.html)
