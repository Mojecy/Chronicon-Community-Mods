# Chronicon Community Mods

[**下载玩家版 v1.1 Beta**](https://github.com/Mojecy/Chronicon-Community-Mods/releases/download/v1.1-beta/Chronicon-Community-Mods-1.1-beta.zip) · [4K 实机对比](#4k-实机对比) · [图文公告](docs/announcement-zh.md) · [发布说明](https://github.com/Mojecy/Chronicon-Community-Mods/releases/tag/v1.1-beta) · [English](docs/English.md) · [反馈问题](https://github.com/Mojecy/Chronicon-Community-Mods/issues)

为《Chronicon》提供两个可独立开关的模组。高刷新率让镜头和角色移动更连贯，简中 UI 让装备词条、任务和对白更容易阅读。安装器支持中文和英文，可以一键恢复原版。

> **适用范围**　[Steam 版 Chronicon](https://store.steampowered.com/app/375480/Chronicon/) · Windows x64 · 1.63.2 · Build 27687625
>
> 这是非官方社区测试版，需自备游戏。版本不符时安装器会停止操作。

![安装器，可独立选择高刷新率和中文界面美化](docs/installer-zh.png)

## 快速安装

1. 退出游戏并等待 Steam 更新完成。下载 **[Chronicon-Community-Mods-1.1-beta.zip](https://github.com/Mojecy/Chronicon-Community-Mods/releases/download/v1.1-beta/Chronicon-Community-Mods-1.1-beta.zip)**。安装器未签名，运行前请核对[压缩包的 SHA-256](docs/release-sha256.txt)。
2. 解压并运行 `ChroniconMods.exe`，核对识别出的游戏目录。手动选择时，选同时包含 `Chronicon.exe` 和 `data.win` 的文件夹。
3. 勾选所需组件，点击 **应用更改**。验证完成后从 Steam 启动游戏。社区 1.0 Beta 用户可保留备份直接升级，其他修改相同文件的补丁请先恢复原版。

## 高刷新率

在系统中选择 **120–240 Hz**，在游戏中开启 **垂直同步**，使用单人单视角。需要支持 Direct3D 11 功能级别 11.0 的显卡。只安装高刷时保留原版 UI，其他语言玩家也可以单独使用。

游戏逻辑维持每秒 60 次更新。镜头、角色和可跟踪物件的位置会在两次更新之间插值。NPC 名牌、守卫喊话和季节活动入口文字随镜头移动。精灵动作保留原动画帧。失焦、分屏、关闭垂直同步或刷新率超出范围时，恢复原版输出。

**240 Hz 为实验性支持。** 两轮 4K 离屏测试平均每秒提交 240.01 和 239.99 张画面，密集场景记录到的最长提交间隔为 11.356 毫秒。尚未在 240 Hz 显示器上验证实际输出。超过 180 Hz 可能增加 CPU 占用，卡顿时可尝试 144 或 165 Hz。[查看测试方法与结果](TESTS.md)

## 简体中文界面

游戏语言选简体中文。把 **HUD尺寸(自适应)**、**物品栏尺寸(自适应)** 和 **杂项文本尺寸** 都设为 **4 倍**，分别适配血蓝条和快捷栏、背包、对话。较低档位保留手动缩放。「提示/界面最大缩放」单独控制提示卡。

| 游戏分辨率 | 面板实际缩放 | 目标正文字号 | 任务追踪宽度 |
| --- | ---: | ---: | ---: |
| 1920 × 1080 | 2.25× | 18 px | 360 px |
| 2560 × 1440 | 3× | 24 px | 480 px |
| 3840 × 2160 | 4.5× | 36 px | 720 px |

小地图、时钟和菜单页脚也做了适配。全屏采用无边框模式，以减少中文输入法候选框引起的缩窗。其他分辨率保留原布局比例。

## 4K 实机对比

左侧为原版，右侧为启用模组后的画面。点击任意截图查看 **3840 × 2160** 原图。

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

退出游戏，打开安装器，点击 **恢复原版**。游戏更新前也建议先恢复。安装器在游戏目录下保留 `ChroniconModBackup-27687625`，请保留其中的两份原始文件。安装器不读写角色存档。

- 安装、恢复或校验失败时，请先看[完整说明](README-zh.txt)。
- [提交问题](https://github.com/Mojecy/Chronicon-Community-Mods/issues/new)时请附分辨率、刷新率、显卡、游戏版本和复现步骤。高刷问题可附备份目录里 `Motion.log` 对应时段的几行。请隐去个人信息，勿上传游戏文件、存档或整个备份目录。

## 开发资料

仓库包含安装器和渲染源码、验证工具、预制的 UI 与字形图集差分。游戏文件由安装器在玩家本机生成。UI 制作工具链未全部包含。字体声明与许可仅适用于相应字体。

[构建说明](BUILD.md) · [测试记录](TESTS.md) · [字体来源与许可](FONT-NOTICES.txt)
