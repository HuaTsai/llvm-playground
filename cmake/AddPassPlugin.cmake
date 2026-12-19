# add_pass_plugin(<名稱> <來源檔...>)
# 建一個可用 opt -load-pass-plugin 載入的 .so，所有 pass 共用的設定都在這裡。
function(add_pass_plugin name)
  add_library(${name} MODULE ${ARGN})

  # LLVM 的標頭與巨集（-D_GNU_SOURCE 等），都來自 find_package(LLVM)
  target_include_directories(${name} SYSTEM PRIVATE ${LLVM_INCLUDE_DIRS})
  separate_arguments(_defs NATIVE_COMMAND "${LLVM_DEFINITIONS}")
  target_compile_definitions(${name} PRIVATE ${_defs})

  # 和 LLVM 一致：LLVM 預設不開 RTTI
  if(NOT LLVM_ENABLE_RTTI)
    target_compile_options(${name} PRIVATE -fno-rtti)
  endif()

  # macOS 要允許未定義符號，執行時由 opt 提供（Linux 預設就允許）
  if(APPLE)
    target_link_options(${name} PRIVATE -undefined dynamic_lookup)
  endif()

  # 輸出成 build/lib/<名稱>.so，不要 lib 前綴
  set_target_properties(${name} PROPERTIES
    PREFIX ""
    LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

  # 記下這個 plugin，讓最上層的 check 知道要先建它
  set_property(GLOBAL APPEND PROPERTY PASS_PLUGINS ${name})
endfunction()
