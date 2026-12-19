# ---- 1. 專案基本設定 ----
cmake_minimum_required(VERSION 3.20)
project(LLVMPractices LANGUAGES CXX)

# ---- 2. 找 LLVM（整個 repo 只找這一次）----
# 用 cmake -DLLVM_DIR=<llvm>/lib/cmake/llvm 指定要用哪一份 LLVM
find_package(LLVM REQUIRED CONFIG)
message(STATUS "Using LLVM ${LLVM_PACKAGE_VERSION} from ${LLVM_DIR}")

# ---- 3. 全部 pass 共用的編譯設定 ----
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)   # 給 VS Code 的 build/compile_commands.json

# ---- 4. 載入 add_pass_plugin()，再把每個 pass 加進來 ----
include(cmake/AddPassPlugin.cmake)

add_subdirectory(llvm-first-pass)
# add_subdirectory(llvm-next-pass)   ← 下一個主題時再打開
# 新增 pass：建資料夾，在這裡加一行 add_subdirectory

# ---- 5. lit 測試：ninja -C build check 一次跑完所有 pass ----
find_program(LIT_COMMAND NAMES llvm-lit lit
             HINTS ${LLVM_TOOLS_BINARY_DIR} REQUIRED)
configure_file(lit.site.cfg.py.in ${CMAKE_BINARY_DIR}/lit.site.cfg.py @ONLY)

get_property(ALL_PASS_PLUGINS GLOBAL PROPERTY PASS_PLUGINS)
add_custom_target(check
  COMMAND ${LIT_COMMAND} -sv ${CMAKE_BINARY_DIR}
  DEPENDS ${ALL_PASS_PLUGINS}
  USES_TERMINAL)
