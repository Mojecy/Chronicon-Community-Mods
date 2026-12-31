# Chronicon Community Mods

[**下载玩家版 v1.2.3 RC4**](https://github.com/Mojecy/Chronicon-Community-Mods/releases/download/v1.2.3-rc4/Chronicon-Community-Mods-1.2.3-rc4.zip) · [4K 实机对比](#4k-实机对比) · [图文公告](docs/announcement-zh.md) · [发布说明](https://github.com/Mojecy/Chronicon-Community-Mods/releases/tag/v1.2.3-rc4) · [English](docs/English.md) · [反馈问题](https://github.com/Mojecy/Chronicon-Community-Mods/issues)

高刷新率让跑图更顺，简中 UI 放大装备词条和任务文字，战斗特效减光可以分别调低自身和召唤物的特效。三个组件可以独立开关。

> **适用范围**　[Steam 版 Chronicon](https://store.steampowered.com/app/375480/Chronicon/) · Windows x64 · 1.63.2 · Build 27687625
>
> 这是非官方社区测试版，需自备游戏。版本不符时安装器会停止操作。

## v1.2.3 RC4 测试版 · 地狱火雨减光

装备词条「地狱火」触发的火雨现在会跟随「自身」档位变淡。确认由召唤物施放的火雨跟随「召唤物」档位。

劝化骑建议先用 **自身 10%**，召唤物保持原档。火球、拖尾、照明和落地爆闪都会减光。10% 和 25% 还会减少同一区域内重复绘制的火球和爆闪。选 50% 或更高可以保留全部轨迹。敌方和无法确认来源的火雨保持原样。

RC3 用户使用 RC4 测试包时，退出游戏并保留原版备份，解压后打开安装器，确认原档位并点击「应用更改」。[离线验证](TESTS.md)覆盖了密集叠加和敌我混合场景，实战帧率仍待确认。

## v1.2.3 RC3 修复右上角任务标题截断

RC2 升级至 RC3 时，仅启用简中界面的组合需要更新游戏文件。

完成航海任务后，「又回来了」第一阶段没有目标文字，右上角的追踪栏可能只显示半个标题。RC3 会为单独出现的任务标题留足高度，任务目标和进度保持原样。

[离线检查](TESTS.md)覆盖 105 个任务标题和 199 条目标，其中 5 条目标为空。实际游玩中的显示效果仍待确认。

![安装器示例，自身 10%、召唤物 100%](docs/installer-zh.png)

## 快速安装

1. 退出游戏并等待 Steam 更新完成。下载 **[Chronicon-Community-Mods-1.2.3-rc4.zip](https://github.com/Mojecy/Chronicon-Community-Mods/releases/download/v1.2.3-rc4/Chronicon-Community-Mods-1.2.3-rc4.zip)**。安装器未签名，运行前请核对[压缩包的 SHA-256](docs/release-sha256.txt)。
2. 解压并运行 `ChroniconMods.exe`，核对识别出的游戏目录。手动选择时，选同时包含 `Chronicon.exe` 和 `data.win` 的文件夹。
3. 选好组件，点 **应用更改**。验证完成后从 Steam 启动。从社区版 1.0 至 1.2.3 RC3 升级的用户请保留原版备份，出现升级提示时沿用原选择即可。其他修改相同文件的补丁请先用原工具还原。

## 战斗特效减光

**玩劝化骑的朋友，先把「自身」调到 10%，再和 25% 对比。** 试试在同一张图拉一群怪，观察新星连爆时能否看清脚下的预警圈，以及战锤的轨迹是否还清楚。两轮请保持召唤物档位不变，关闭「舒适预设」。

- 保留 **10%** 档。劝化光弹、战锤风暴锤尾、神圣新星、驱逐和女神化身的审判爆炸都补上了减光。RC2 还修复了驱逐的两处爆发偶尔恢复原亮度的问题。
- 其他职业也补上了部分特效，包括龙之践踏、霜爆之箭、火焰风暴、战斧新星、光芒之矛和激光无人机的部分弹道。
- [RC2 离线测试](https://github.com/Mojecy/Chronicon-Community-Mods/blob/v1.2.3-rc2/TESTS.md)中，驱逐的 64 个专项用例全部通过，检查的 18 个预警、敌方效果及共用函数与原版一致。怪群里多层特效和泛光叠加后的实际观感仍待实机验证。[查看覆盖范围](FX-COVERAGE.md)

自身和召唤物各有 **10%、25%、50%、75%、100%** 五档。数值越小，支持的特效越淡。想保留机械师的枪火，只压低无人机闪光，可以先试 **自身 100%、召唤物 25%**。两项都设为 100% 可关闭减光。

档位控制部分友方图层的透明度或加色粒子的亮度。技能光源会保留部分地面照明，多层特效仍可能叠得很亮。部分无人机的炮管会跟开火闪光一起变淡。敌方预警和来源不明的效果沿用原绘制参数。

**如果怪物预警或弹道变淡**，请关闭减光并点击「应用更改」，再[反馈地图、敌人、技能、两个档位和舒适预设状态](https://github.com/Mojecy/Chronicon-Community-Mods/issues/new)。

**舒适预设** 单独修改全局闪光、震屏、泛光和热浪设置，可能影响敌我双方的光晕。只需调节友方特效时请保持关闭。

## 高刷新率

保留 1.2.2 RC1 的热浪地图修复。兽人荒原已实机复测，开启热浪跑图时角色移动重影已消失。

在系统中选择 **120–240 Hz**，在游戏中开启 **垂直同步**，使用单人单视角。需要支持 Direct3D 11 功能级别 11.0 的显卡。只安装高刷时保留原版 UI，其他语言玩家也可以单独使用。

游戏逻辑维持每秒 60 次更新。镜头、角色和可跟踪物件的位置会在两次更新之间插值。NPC 名牌、守卫喊话和季节活动入口文字随镜头移动。精灵动作保留原动画帧。失焦、分屏、关闭垂直同步或刷新率超出范围时，恢复原版输出。

**240 Hz 为实验性支持。** 1.2.1 已在 4K 离屏场景检查 120、144、160、165 和 240 Hz 的角色与台词位置。其他显示配置和密集战斗表现仍需实机验证。

## 简体中文界面

游戏语言选简体中文。把 **HUD尺寸(自适应)**、**物品栏尺寸(自适应)** 和 **杂项文本尺寸** 都设为 **4 倍**，分别适配血蓝条和快捷栏、背包、对话。较低档位保留手动缩放。「提示/界面最大缩放」单独控制提示卡。

| 游戏分辨率 | 面板实际缩放 | 目标正文字号 | 任务追踪宽度 |
| --- | ---: | ---: | ---: |
| 1920 × 1080 | 2.25× | 18 px | 360 px |
| 2560 × 1440 | 3× | 24 px | 480 px |
| 3840 × 2160 | 4.5× | 36 px | 720 px |

小地图、时钟和菜单页脚也做了适配。全屏采用无边框模式，以减少中文输入法候选框引起的缩窗。其他分辨率保留原布局比例。

## 4K 实机对比

下方沿用 1.1 版的实机截图，展示简中 UI 的变化。左侧为原版，右侧为启用模组后的画面。点击任意截图查看 **3840 × 2160** 原图。

### 主菜单

「继续游戏」和英文角色名现在一起居中显示。再看「本地多人游戏」这行长文字，按钮上下都留出了空隙。

| 原版 | 启用模组 |
| :---: | :---: |
| [![主菜单 · 原版](docs/screenshots/menu-original.png)](docs/screenshots/menu-original.png) | [![主菜单 · 启用模组](docs/screenshots/menu-mod.png)](docs/screenshots/menu-mod.png) |

### 城镇

右侧任务栏更宽，任务名和目标之间留出了间距。放大左下角，可以对比血量、法力值和技能按键的字号。

| 原版 | 启用模组 |
| :---: | :---: |
| [![城镇 · 原版](docs/screenshots/town-original.png)](docs/screenshots/town-original.png) | [![城镇 · 启用模组](docs/screenshots/town-mod.png)](docs/screenshots/town-mod.png) |

### 战斗

在光线较暗的上层神殿大厅，最容易看出差别的是怪群上方的橙色伤害数字和角色头顶蓝色的「+16」。

| 原版 | 启用模组 |
| :---: | :---: |
| [![战斗 · 原版](docs/screenshots/combat-original.png)](docs/screenshots/combat-original.png) | [![战斗 · 启用模组](docs/screenshots/combat-mod.png)](docs/screenshots/combat-mod.png) |

### 加载画面

画面中央的「检查存档文件」和自动存档说明放大了，底部也能完整显示手柄数量和键鼠提示。

| 原版 | 启用模组 |
| :---: | :---: |
| [![加载画面 · 原版](docs/screenshots/loading-original.png)](docs/screenshots/loading-original.png) | [![加载画面 · 启用模组](docs/screenshots/loading-mod.png)](docs/screenshots/loading-mod.png) |

### 编年史装置入口

启用模组后，进区提示显示在画面上方。点开原图，可以同时看清守卫名牌、右侧任务目标和左下角的技能按键。

[![启用模组后的编年史装置入口](docs/screenshots/entrance-mod.png)](docs/screenshots/entrance-mod.png)

> 城镇和战斗截图取自相同区域的不同瞬间。左上角的 60 和 160 FPS 是截图时的读数，实际帧率会随硬件和场景变化。

## 卸载和反馈

退出游戏，打开安装器，点击 **恢复原版**。游戏更新前也建议先恢复。安装器在游戏目录下保留 `ChroniconModBackup-27687625`，请保留其中的两份原始文件。安装器不读写角色存档。若另行启用过舒适预设，请再点 **还原设置**。

- 安装、恢复或校验失败时，请先看[完整说明](README-zh.txt)。
- [提交问题](https://github.com/Mojecy/Chronicon-Community-Mods/issues/new)时请附分辨率、刷新率、显卡、游戏版本和复现步骤。高刷问题可附备份目录里 `Motion.log` 对应时段的几行。请隐去个人信息，勿上传游戏文件、存档或整个备份目录。

## 开发资料

仓库包含安装器和渲染源码、验证工具、预制的 UI 与字形图集差分。游戏文件由安装器在玩家本机生成。UI 制作工具链未全部包含。字体声明与许可仅适用于相应字体。

[下载 RC4 开发包](https://github.com/Mojecy/Chronicon-Community-Mods/releases/download/v1.2.3-rc4/Chronicon-Community-DevKit-1.2.3-rc4.zip) · [构建说明](BUILD.md) · [测试记录](TESTS.md) · [字体来源与许可](FONT-NOTICES.txt)
