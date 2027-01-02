# 构建与测试 / Build and test

**[v2.9-Relink 双刀配装、战斗与任务菜单 / Dual Blades combat and quest menus](docs/planner.md)** · 使用本地数据构建 `--planner`。曙光风格出发时使用已保存配装，回村可切回 GU。Build with local data. Saved sets apply on departure in Sunbreak style. Switch back to GU in town.

v2.9-Relink 使用 [Relink e1fd3f61](https://github.com/MHRelink/MHGUXX-Relink/tree/e1fd3f617afe0b21fa5bc4806cfa9f98b0e6d743/runtime) 的 RM 头文件。Windows x64 在 Linux Wine 下离线实测，Android ARM64 只验证构建。双刀与配装使用同一份 `sunbreak_api.h`。启用冰狼龙劫血挑战需要配装 v2.9-Relink、双刀 v3.7-Relink 和团队冰狼龙任务。普通 GU 任务无需安装冰狼龙。

v2.9-Relink was built with the RM headers at Relink e1fd3f61. Windows x64 was tested offline under Wine on Linux. Android ARM64 is build-checked only. The weapon and planner share `sunbreak_api.h`. The optional Bloodblight challenge requires Loadouts v2.9-Relink, Dual Blades v3.7-Relink and the team’s Lunagaron quest. Normal GU quests do not require Lunagaron.

## v0.4-Relink · 默认构建与历史验证 / Default build and previous tests

本仓的核心只依赖 [Relink 原生 RM 头文件](https://github.com/MHRelink/MHGUXX-Relink/tree/f5de4fabf10672e504ce26756f0c6c1b640ba28a/runtime) 和平台工具链，不需要游戏素材。Linux 使用 Python 3.11+、GCC、MinGW-w64 x64 和 Android NDK r27c。设置下列变量。SDK 路径指向含 `runtime/mod_native.h` 与 `runtime/mod_native_resources.h` 的完整源码树。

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

已在上游 f5de4fab 的 ABI 18 头文件上构建，清单指定 ABI 17。两端初始化检查 992 字节的 v17 视图。测试程序在内存中模拟存档和设置接口。双刀构建、武器测试与私有输入要求由[团队双刀工程](https://github.com/MHRelink/MHGUXX-Mod-Compatibility/tree/main/sources/rise-db)维护。

Tested with upstream ABI 18 headers from f5de4fab. The manifest selects the frozen 992-byte v17 view on both targets. The host unit tests use in-memory settings and saves. The [team weapon project](https://github.com/MHRelink/MHGUXX-Mod-Compatibility/tree/main/sources/rise-db) maintains its own build instructions, weapon tests and private input requirements.

## 测试开关和菜单字体 / Trial mode and menu font

普通构建默认关闭临时全解锁。开发时可在上方构建命令后加 `--test-unlock`。两端从同一开关构建。只回滚试用期间的核心配装，GU 确认换装按原生规则处理，生产路径仍可在关闭试用后验证。`tests/run.py` 会对两种配置分别执行同一组测试。

The default build omits Unlock Trial. Pass `--test-unlock` to `build.py` to include this temporary option on both platforms. Core profile edits during the trial stay in memory. Standard GU changes still follow GU rules. The test runner builds and executes both configurations.

`assets/panels.otf` 是 [Noto Sans CJK SC Medium](https://github.com/notofonts/noto-cjk) 2.004 的子集，附带 [SIL OFL 1.1](assets/OFL.txt)。预生成字形随包提供。需要更新字形时安装 fontTools 并运行 `python3 -B tools/menu_font.py /path/to/NotoSansCJK-Medium.ttc`。运行时通过 Relink 的可选字体接口加载，缺少该接口会沿用宿主字体。

The stage includes the Noto Sans CJK SC Medium 2.004 subset and its OFL license. To update glyphs, install fontTools and run the command above. The optional Relink font service falls back to the host font when unavailable.

若安装了 [RM Tools](https://github.com/MHRelink/MHGUXX-RM-Tools)，可按下列命令检查。普通构建或测试构建单独选一个暂存目录。不要在包中放入 `data/`、存档或启用列表。

With RM Tools available, run these checks on a single stage. Keep profile data, saves and enablement lists out of the ZIP.

```bash
python3 -B -m rmtool check --relink "$MHGU_RELINK_SDK" "$work/stage/runtime_mods/sunbreak-core"
python3 -B -m rmtool audit --relink "$MHGU_RELINK_SDK" "$work/stage/runtime_mods/sunbreak-core"
python3 -B -m rmtool universal "$work/stage" --resource runtime_mods/sunbreak-core/assets/panels.otf --resource runtime_mods/sunbreak-core/assets/OFL.txt
```

### v1.2 本地数据 / Local data

用当前 `tools/graduation.py` 在新目录重新生成本地数据，再以该目录作为 `--planner` 参数。旧头文件缺少每把双刀的匠扩展表，编译会失败。仅新增扩展数据时沿用原方案指纹，装备索引或其他原有字段变化仍会触发旧数据保护。不要上传生成文件。

Regenerate the private inputs in a fresh directory with the current `tools/graduation.py` before building. The planner requires `PLAN_TAKUMI`. Existing loadouts keep their indices and fingerprint when only the extension table is added.
