# LLVM Playground

GPU 編譯器學習路線（LLVM → MLIR → Triton）的 LLVM 實作練習。每個主題一個資料夾，裡面有說明、可以跑的程式碼、lit 測試，以及要回答的題目。

## 規劃與進度

這個 repo 只負責路線裡 LLVM 那一段，目標是學到足夠往 MLIR 走，不是把 LLVM 學完。

**結束條件**，三件事都做得到就收尾：

1. 打開 LLVM 原始碼裡一個真的 pass（例如 `InstCombine` 的某一條規則或 `LICM`），讀得懂它在做什麼。
2. 自己寫得出一個用到 analysis 的 loop 最佳化，附 lit 測試。
3. 能把一段 IR 經過 NVPTX backend 變成 PTX，並說得出中間經過哪些階段。

| 主題                                 | 資料夾                                 | 重點                                                        | 狀態                |
| ------------------------------------ | -------------------------------------- | ----------------------------------------------------------- | ------------------- |
| 1. 跑起第一個 LLVM pass              | [`llvm-first-pass/`](llvm-first-pass/) | plugin、lit、FileCheck                                      | 完成（第 5 題待補） |
| 2. 常數折疊：第一個會修改 IR 的 pass | [`llvm-const-fold/`](llvm-const-fold/) | 第一次修改 IR                                               | 進行中              |
| 3. 死碼消除                          | 未建立                                 | use-def chain、刪除指令的正確做法                           | 未開始              |
| 4. SSA 與 `mem2reg`                  | 未建立                                 | phi、dominance，後面所有主題的基礎                          | 未開始              |
| 5. 使用 analysis                     | 未建立                                 | `DominatorTree`、`LoopInfo`、`PreservedAnalyses` 真正的用途 | 未開始              |
| 6. 一個 loop pass（LICM）            | 未建立                                 | 把前面的主題串起來                                          | 未開始              |
| 7. 資料流分析                        | 未建立                                 | liveness 或 reaching definitions，對應 CS 6120              | 未開始              |
| 8. NVPTX backend 導覽                | 未建立                                 | IR 到 PTX，銜接 GPU 那一段                                  | 未開始              |

以主題 1 的份量（約 6 小時）估，主題 3 到 8 大約還要 35 到 40 小時。

這份規劃會隨進度調整：主題 3 之後的內容、順序和數量都還沒定案，每做完一個主題就回頭檢查一次。目前已知可能會動的地方：

- 想早點進 MLIR 的話，主題 7 可以跳過，MLIR 的 dialect 轉換比較少用到手寫的資料流分析。
- 主題 8 預設只走一遍流程。要讀 SelectionDAG 和 instruction selection 的話會多出兩三個主題，而 Triton 那一段用不太到。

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
3. 寫完後請 Claude 批改，回頭檢查上面的規劃要不要調整，再產生下一個主題。

## 參考

- [CS 6120: Advanced Compilers 自學版](https://cs.cornell.edu/courses/cs6120/2025fa/self-guided)（Cornell）
- [LLVM: Writing an LLVM Pass](https://llvm.org/docs/WritingAnLLVMNewPMPass.html)
