# Chronicon 社区模组 1.2.3 RC6

## 直接编译安装器

在可写的新目录解压开发包。Windows x64、.NET Framework 4.8、Python 3.12 下执行以下命令。生成的安装器在 `stage/ChroniconMods.exe`，C# 编译时间等因素可能改变安装器哈希。安装后的游戏文件按 `installer/Catalog.cs` 和 `installer/FxCatalog.cs` 校验。

```powershell
python -B build_installer.py
```

安装器只嵌入八份差分。额外的 `ui-base.gz` 仅供重建中文 UI 中间文件。开发包附带 1.1 的 UI 和字体资源差分、排版源码、渲染和安装器源码，不含字形生成工具、游戏原件或存档。请勿分发重建出的本机游戏文件。

## 重建各组件

使用你自己的 Steam Windows x64 Build 27687625 原版文件。在干净目录执行。以下版本通过了本次构建，Zig 0.13.0、D3DCompiler_47、pefile 2024.8.26、numpy 2.3.5、unicorn 2.1.4。保持 Python 断言开启。将前三个路径改成本机路径。

```powershell
$exe = 'C:\Original\Chronicon.exe'
$data = 'C:\Original\data.win'
$env:ZIG = 'C:\tools\zig\zig.exe'
python -B verify_payloads.py $exe $data --write-ui-base --write-ui-data
python -B render/build.py --test
python -B render/link.py --fps $exe
python -B render/link.py --ui ui-intermediate.bin
python -B render/link.py ui-intermediate.bin
python -B render/link.py --fxalone $exe
python -B render/link.py --fx --fps $exe
python -B render/link.py --fx --ui ui-intermediate.bin
python -B render/link.py --fx ui-intermediate.bin
python -B render/verify_glyph.py $exe
python -B render/audit_fps.py $exe
python -B render/verify.py --fps
python -B render/verify.py
python -B make_patch.py $exe $data ui-atlas.bin
python -B make_fx.py $exe
python -B verify_payloads.py $exe $data --fx
python -B render/verify_fx.py
python -B build_installer.py
```

`make_patch.py` 更新三份基础组件差分、字形资源差分和校验表。`make_fx.py` 更新四份减光差分和 196 种特效组合的 SHA-256。旧版识别表保存在 `installer/LegacyCatalog.cs`、`installer/PrevCatalog.cs`、`installer/PrevFxCatalog.cs` 、`installer/Rc122FxCatalog.cs`、`installer/Rc123FxCatalog.cs` 和 `installer/Rc123R2Catalog.cs`。不要覆盖旧表。中间文件只供本地重建，已存在时脚本会中止。修改中文 UI 代码后，需先核查生成结果，再更新 `make_patch.py` 的 UI_EXE 校验值。

普通文字的纵坐标计算在 `render/glyph_y.py`，只用于中文 UI。高刷对话在 `render/speech_sites.py` 和 `render/integration.h`，仅在绘制气泡时查找当前帧已接受的角色位移。安装器、渲染地址和分类均与指定游戏构建绑定。

## 1.2.3 RC6 简中提示框回归

`render/build.py` 为带简中的组合单独编译 `cameraUI.obj` 和 `fx3.obj`。只有四个带简中的组合会定义 `UI_TIPS`。旧版 RC5 的识别表为 `installer/Rc123R5Catalog.cs`。

`render/tooltip_sites.py` 列出动态测量普通文字的调用点。链接时会检查调用的函数、参数个数和原始字节。掠夺目标的宽度和高度计算需与绘制时的图标和两层缩进一致。`render/tooltip.h` 负责按段确认换行和选择带数字的短分句断点。它与 `flow.h` 共用已有的测高及绘制入口，不改语言文件。

重建组件后，使用本机 1.63.2 的原版简中语言目录运行以下测试。若要核对旧版表现，可在命令末尾加 `--previous` 和本地 RC5 编译出的 `render/ChroniconUI.exe` 路径，旁边须保留对应的 `mapUI.json`。

```powershell
python -B render/verify_tooltip.py ui-atlas.bin 'C:\Games\Chronicon\locale\CN'
```

## 1.2.3 RC5 渲染与兼容

RC4 的 96 组旧摘要保存在 installer/Rc123R4Catalog.cs。RC5 的四套模板保留原先 96 个组合的索引，后接 96 个开启地板柔光减弱的组合，最后是 4 个只开地板开关的组合。加上四种基础模式，共 200 种选择。CHRVFX12 标志后依次为自身比例、召唤物比例、0xAA 关闭或 0xAB 开启地板选项、0x55 结尾。

render/fx5_sites.py 固定额外调用位置。render/scope.h 处理持有者、牵引线、逻辑帧与地图状态，render/density.h 管理局部亮度，render/ground5.h 仅处理已确认的熔岩池重复柔光。render/verify_fx.py 载入 tests/templar5.py、tests/density5.py 和 tests/ground5.py 三段模拟用例。请保持三个文件与开发包目录结构一致。

## 1.2.3 RC4 减光路径

保留 `installer/Rc123R3Catalog.cs` 中的 96 份 RC3 减光组合校验值。四个基础组合继续用当前校验表。地狱火雨的计数逻辑在 `render/hellfire.h`，只在场景绘制期间生效。链接时核对 Draw_0 入口、函数名和 DIR64 重定位。高刷模式将场景绘制转交原有的 sampleScene。

render/particle_sites.py 同时提供链接清单和运行时检查表。render/build.py 生成 particle_table.inc。修改调用清单后请先重新编译，再运行 link.py。链接步骤检查原版哈希、原调用目标、参数数量和粒子接口引用。render/particles.h 仅在匹配的调用点调整颜色。render/protected_fx.py 记录原版预警和共享函数的校验范围。运行 render/verify_fx.py 会验证四种基础组合及 196 种特效组合的哈希，并在模拟实例上检查减光和放行路径。

## 离线回归

热浪场景可以单独运行。在开发包根目录执行 `python -B tests/input_tests.py`，需要 Windows x64、D3DCompiler_47、D3D11 WARP 和 Zig（在 PATH 中或设置 `ZIG` 为绝对路径）。脚本在临时目录编译测试着色器和场景，不需要游戏文件。传入另一个版本的 `render` 目录可以做对照，例如 `python -B tests/input_tests.py ..\v1.2.1\render`。每种分辨率应输出 `RESULT failed=0/6`。

以下完整回归在重建组件后运行。

```powershell
Push-Location render
.\timing_test.exe
.\scene_test.exe 512 320 warp
foreach ($hz in 120,144,160,165,240) {
    .\present_test.exe 2 18 0 0 0 0 0 0 5 0 0 1 1 $hz
}
& $env:ZIG cc -target x86_64-windows-gnu -march=x86_64 -O2 -g0 -Werror test_friendly.c -o test_friendly.exe
& .\test_friendly.exe
Pop-Location
$csc = "$env:WINDIR\Microsoft.NET\Framework64\v4.0.30319\csc.exe"
& $csc /nologo /codepage:65001 /platform:x64 /out:stage\Upgrade121Tests.exe tests\Upgrade121Tests.cs installer\Patch.cs installer\Mode.cs installer\Catalog.cs installer\FxCatalog.cs installer\LegacyCatalog.cs installer\PrevCatalog.cs installer\PrevFxCatalog.cs installer\Rc122FxCatalog.cs installer\Rc123FxCatalog.cs installer\Rc123R2Catalog.cs installer\Rc123R3Catalog.cs installer\Rc123R4Catalog.cs installer\Rc123R5Catalog.cs
& .\stage\Upgrade121Tests.exe
& $csc /nologo /codepage:65001 /out:stage\ComfortTests.exe tests\ComfortTests.cs installer\Comfort.cs
& .\stage\ComfortTests.exe
& $csc /nologo /debug:full /codepage:65001 /platform:x64 /define:TEST,CLIENT /out:stage\Window12Tests.exe /r:System.Windows.Forms.dll /r:System.Drawing.dll tests\Window12Tests.cs installer\Window.cs installer\Mode.cs
& .\stage\Window12Tests.exe
```

以下安装测试会建立临时副本，需退出游戏后执行。不要把正式游戏目录作为输出目录。

```powershell
python -B tests/test_install.py $exe $data
python -B tests/test_fx.py $exe $data
# 如果已有解压后的 1.2.3 RC5 开发包，可以另外验证升级和还原
python -B tests/test_upgrade.py $exe $data ..\v1.2.3-rc5
```

## 安装器命令行

无参数打开双语界面。`--check` 仅读。其余操作会写入指定游戏目录，需先退出游戏。旧的 `--motion`、`--ui`、`--both`、`--restore` 均关闭选择性减光。新命令 `--fx` 接受基础组合 original、motion、ui 或 both，随后是自身与召唤物的保留百分比，各限 10、25、50、75、100。可在两个比例后、游戏目录前加入 --ground-light，单独启用怪物地板重复装饰光减光时使用 --fx original 100 100 --ground-light 加游戏目录。省略开关会关闭该选项。以下示例只检查当前状态。

```powershell
& .\stage\ChroniconMods.exe --check 'C:\Games\Chronicon'
```

舒适预设只能在图形界面单独确认。恢复原版游戏文件时不改该设置。

## 减光隔离测试

按上文生成四套减光模板和档位目录后运行。需要 pefile、unicorn、numpy，开启 Python 断言。$exe 和 $data 分别指向原版 Chronicon.exe 和 data.win。输出的 sample-emissions.json 需要使用未占用的文件名。以 TESTS.md 的限制说明为准。

~~~powershell
python -B tests/expulsion.py render
python -B tests/hellfire.py $exe render
python -B tests/native/verify_native.py $exe render --strict
python -B tests/native/verify_templar.py $exe render --strict
python -B tests/nova/verify_nova.py $exe render --strict --matrix --dump sample-emissions.json
python -B tests/overlap.py $exe $data sample-emissions.json
~~~

最后一项的 max_fraction 为红通道饱和占比峰值。mean_warning 与 min_warning 仅是额外叠加半透明探针的模拟读数，不代表游戏实际预警的亮度。

## RC3 任务栏回归

生成四种简中程序和 ui-atlas.bin 后，使用本机 1.63.2 的原版简中任务表执行以下命令。两项检查都无需启动游戏。

~~~powershell
python -B render/verify_quest.py
python -B render/verify_quest_text.py render/ChroniconFx3.exe ui-atlas.bin 'C:/Games/Chronicon/locale/CN/quests'
~~~
