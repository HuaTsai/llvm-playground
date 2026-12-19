import os
import lit.formats

config.name = "LLVMPractices"
config.test_format = lit.formats.ShTest(execute_external=False)
config.suffixes = [".ll"]
# 從 repo 根目錄往下找所有 */test/*.ll
config.test_source_root = os.path.dirname(__file__)
config.test_exec_root = config.obj_root
config.excludes = ["build", "examples", "cmake", ".git", ".vscode"]

config.environment["PATH"] = os.pathsep.join(
    [config.llvm_tools_dir, config.environment.get("PATH", "")])

# %shlibdir/HelloWorld%shlibext → build/lib/HelloWorld.so
config.substitutions.append(("%shlibdir", config.plugin_dir))
config.substitutions.append(("%shlibext", config.shlib_ext))
