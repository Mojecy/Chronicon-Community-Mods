# Chronicon Community Mods · 1.1 beta

## 范围与依赖

这里提供安装器 C# 源码、高刷新率渲染 C / HLSL 源码、补丁差分和验证工具。UI 的基础修改和字体图集以差分交付，换行逻辑见 `render/flow.h`。此包不包含生成字形图集的全部工具、字体文件或游戏原件。只适用于 Windows x64 的 Steam Build 27687625。请勿发布你本机还原出的可执行文件和资源。

## 编译安装器

在独立、可写的目录解压源码包，使用 64 位 Windows、.NET Framework 4.8 和 Python 3.12。以下命令只调用系统自带的 C# 编译器，将包内现成的四份差分嵌入安装器，无需游戏或额外 Python 依赖。

```powershell
python -B build_installer.py
```

结果在 `stage/ChroniconMods.exe`。不同时间和环境编译出的安装器可能有不同哈希。检查嵌入的补丁以及安装后游戏文件的 SHA-256，参考 `installer/Catalog.cs`。打包的正式版本校验值见 `TESTS.md`。

安装器无参数时显示界面。命令行必须指定动作和本地绝对游戏目录。`--check` 只读，`--motion`、`--ui`、`--both` 分别切换到仅高刷、仅中文 UI 和双组件，`--restore` 恢复原版。后四项直接执行，不弹确认。退出码 0 表示成功，1 表示失败。进程是 Windows 图形程序，自动化调用应等待进程结束，示例见 `tests/test_install.py`。

运行 `--check` 时，状态 0 表示原版，1、2、3 依次为 1.1 高刷、UI 和组合，5、6、7 为对应的 1.0 版本。更新时保留原版备份。可选升级测试需要另备 1.0 beta 原安装器。测试脚本会验证它的哈希。

## 用自己持有的原版文件核对

请将下面的路径换成未打补丁的游戏文件路径。安装测试会建立独立副本，执行前请关闭游戏，预留 2 GB 空间。`verify_payloads.py` 在内存中独立还原并校验差分。`tests/read_only.ps1` 供 Windows PowerShell 5.1 使用，用离线窗口检查中英文界面，不显示窗口。

```powershell
$exe = 'C:\Games\Chronicon\Chronicon.exe'
$data = 'C:\Games\Chronicon\data.win'
python -B verify_payloads.py $exe $data
python -B tests/test_install.py $exe $data
# 可选，从 1.0 升级
python -B tests/test_upgrade.py $exe $data 'C:\Mods\1.0\ChroniconMods.exe'
```

差分为 gzip 压缩的小端命令流，每个整数字段都是 32 位无符号数。文件头依次是 0x314D4843、原始长度、结果长度和命令数。每条命令先给类型、原文件偏移、字节数。类型 0 将原文件对应字节复制到输出末尾，类型 1 随后给出等长的加法差分，逐字节相加并取低 8 位。类型 2 随后给出新增数据。安装器还会校验每份输入和结果的哈希。`pieces/ui-base.gz` 仅供开发复核，未嵌入安装器。

## 可选的原生渲染构建核对

另需 Zig 0.13.0、系统 D3DCompiler_47、Python pefile 2024.8.26、unicorn 2.1.4。保持 Python 断言启用。以下步骤不会启动游戏。中间文件只在第一次生成，已存在时请使用新的解压目录。图形工具链版本可能改变编译结果。下列命令不会更新安装器内置差分。

```powershell
$env:ZIG = 'C:\tools\zig\zig.exe'
python -B verify_payloads.py $exe $data --write-ui-base
python -B render/build.py --test
python -B render/link.py --fps $exe
python -B render/audit_fps.py $exe
python -B render/link.py ui-intermediate.bin
python -B render/link.py --ui ui-intermediate.bin
python -B render/verify.py --fps
python -B render/verify.py
.\render\timing_test.exe
.\render\scene_test.exe 512 320 warp
```

`make_patch.py` 是差分生成器，额外依赖 NumPy。它仅接受匹配的原版与 UI 资源输入，并会重写本目录的差分及 Catalog。普通编译与检查不需要运行。请勿将生成物直接放入游戏目录。

## English

This developer kit contains installer and high-refresh renderer source, verification tools and prebuilt deltas. The base UI and font atlas are supplied as binary differences. The kit does not include the entire UI authoring toolchain. Compile the installer with `python -B build_installer.py` on Windows x64 with Python 3.12 and .NET Framework 4.8. Only the optional checks require your own matching local game files. Set the two paths in the PowerShell examples first. The installer tests operate on temporary copies. Close the game during these tests.

The optional native rendering checks need Zig 0.13.0, D3DCompiler_47, pefile 2024.8.26 and unicorn 2.1.4. Keep assertions enabled. Build in a clean development folder away from the game. Do not distribute generated game files. See TESTS.md for observed results and limits. An independently compiled installer may have a different hash. Compare patched file hashes against installer/Catalog.cs.

With `--check`, status 0 means original. Statuses 1, 2 and 3 identify motion, UI and both in 1.1. Statuses 5, 6 and 7 identify the same combinations in 1.0. The optional upgrade test needs the matching 1.0 beta installer as its last argument.
