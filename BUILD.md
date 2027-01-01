# 构建与测试 / Build and test

本仓的核心只依赖 [Relink 原生 RM 头文件](https://github.com/MHRelink/MHGUXX-Relink/tree/3d63d7183772fb8d83d9442b8c31a3af7779cf38/runtime) 和平台工具链，不需要游戏素材。Linux 使用 Python 3.11+、GCC、MinGW-w64 x64 和 Android NDK r27c。设置下列变量。SDK 路径指向含 `runtime/mod_native.h` 与 `runtime/mod_native_resources.h` 的完整源码树。

The core uses Relink native RM headers and platform toolchains. No game assets are required. On Linux install Python 3.11+, GCC, x64 MinGW-w64 and Android NDK r27c. Point the SDK variable at the full source root containing the native and resources headers.

```bash
export MHGU_RELINK_SDK=/path/to/MHGUXX-Relink
export MHGU_WINDOWS_CC="$(command -v x86_64-w64-mingw32-gcc)"
export MHGU_ANDROID_CLANG="$ANDROID_NDK_HOME/toolchains/llvm/prebuilt/linux-x86_64/bin/clang"
work="$(mktemp -d)"
python3 -B tests/run.py "$work"
python3 -B build.py "$work/stage"
```

使用新的独立暂存目录。核对 `runtime_mods/sunbreak-core` 中的清单、Windows x64 DLL 和 Android ARM64 SO。将暂存目录内的文件放在同一个 ZIP 根目录，保留目录结构。使用官方 RM Tools 时可直接对暂存目录执行 `universal`，无需分平台安装。详见[使用说明](曙光系统核心-使用说明.txt)。

Use a fresh stage. Check the manifest, Windows x64 DLL and Android ARM64 SO in `runtime_mods/sunbreak-core`. Package the contents of the stage together at the root of one ZIP, preserving paths. RM Tools can validate and package the stage with `universal`. See the [player guide](曙光系统核心-使用说明.txt).

本次使用上游 3d63d718 的 ABI 18 头文件，清单指定 ABI 17。两端初始化检查 992 字节的 v17 视图。测试程序在内存中模拟存档和设置接口。双刀构建、武器测试与私有输入要求由[团队双刀工程](https://github.com/MHRelink/MHGUXX-Mod-Compatibility/tree/main/sources/rise-db)维护。

Tested with upstream 3d63d718 ABI 18 headers. The manifest selects the frozen 992-byte v17 view on both targets. The host unit tests use in-memory settings and saves. The [team weapon project](https://github.com/MHRelink/MHGUXX-Mod-Compatibility/tree/main/sources/rise-db) maintains its own build instructions, weapon tests and private input requirements.
