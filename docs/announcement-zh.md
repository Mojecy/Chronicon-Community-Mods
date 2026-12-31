# 《Chronicon》社区补丁 v1.2.1 Beta｜无人机特效可以单独调暗了

[下载玩家安装包](https://github.com/Mojecy/Chronicon-Community-Mods/releases/download/v1.2.1-beta/Chronicon-Community-Mods-1.2.1-beta.zip) · [安装与设置](#安装与设置) · [四组对比](#4k-实机对比)

玩机械师时，想看清自己的枪火，又觉得无人机闪光太亮？打开 **战斗特效减光**，先把自身设为 100%，召唤物设为 25%。如果自己的枪口也晃眼，可以试试下图的 50% / 25%。

![安装器示例，分别调节自身和召唤物的特效](installer-zh.png)

这项功能只调整能识别来源的部分友方特效，保留敌方预警和来源不明的效果。部分无人机的炮管和枪口闪光在同一层，会一起变淡。全局舒适预设会影响双方的光晕，只想减弱友方特效时请保持关闭。

**还修了两处文字问题。** 原先偶尔飘到屏幕上方的小数字是状态层数，现在回到了对应图标上。边走边说话时，气泡底板和文字会跟着说话者一起移动。两项修复已通过离线验证，欢迎反馈实机表现。

以下沿用 1.1 版的实机截图，展示简中界面的布局和字号。

**高刷新率**支持 120–240 Hz。游戏逻辑保持每秒 60 次更新，镜头、角色和部分场景物件在两次更新之间补上移动位置。跑图时，NPC 名牌、守卫喊话和季节活动文字也会跟随镜头。原有精灵动作保留原动画帧。

**简中 UI**调整了中文字体、装备词条、对白换行和菜单对齐。血蓝条、快捷栏、背包格子和右上角任务追踪适配了 1080p、2K 和 4K，目标正文字号分别为 18、24、36 px。还改用了无边框全屏，减少中文输入法弹出时游戏变成小窗口的问题。

[![编年史装置入口，启用高刷新率与简中 UI 后的 4K 实机截图](screenshots/entrance-mod.png)](screenshots/entrance-mod.png)

*编年史装置入口　｜　启用模组后，进区提示显示在画面上方。点开原图，可以同时看清守卫名牌、右侧任务目标和左下角的技能按键。*

## 4K 实机对比

左侧为原版，右侧为启用模组后的画面。点击截图可查看 3840 × 2160 原图。

### 主菜单

「继续游戏」和英文角色名现在一起居中显示。再看「本地多人游戏」这行长文字，按钮上下都留出了空隙。

| 原版 | 启用模组 |
| :---: | :---: |
| [![主菜单 · 原版](screenshots/menu-original.png)](screenshots/menu-original.png) | [![主菜单 · 启用模组](screenshots/menu-mod.png)](screenshots/menu-mod.png) |

### 城镇

右侧任务栏更宽，任务名和目标之间留出了间距。放大左下角，可以对比血量、法力值和技能按键的字号。

| 原版 | 启用模组 |
| :---: | :---: |
| [![城镇 · 原版](screenshots/town-original.png)](screenshots/town-original.png) | [![城镇 · 启用模组](screenshots/town-mod.png)](screenshots/town-mod.png) |

### 战斗

在光线较暗的上层神殿大厅，最容易看出差别的是怪群上方的橙色伤害数字和角色头顶蓝色的「+16」。

| 原版 | 启用模组 |
| :---: | :---: |
| [![战斗 · 原版](screenshots/combat-original.png)](screenshots/combat-original.png) | [![战斗 · 启用模组](screenshots/combat-mod.png)](screenshots/combat-mod.png) |

### 加载画面

画面中央的「检查存档文件」和自动存档说明放大了，底部也能完整显示手柄数量和键鼠提示。

| 原版 | 启用模组 |
| :---: | :---: |
| [![加载画面 · 原版](screenshots/loading-original.png)](screenshots/loading-original.png) | [![加载画面 · 启用模组](screenshots/loading-mod.png)](screenshots/loading-mod.png) |

> 城镇和战斗截图取自相同区域的不同瞬间。左上角的 60 和 160 FPS 是截图时的读数，实际帧率会随硬件和场景变化。

## 安装与设置

适用于 **Steam Windows 64 位版 1.63.2，Build 27687625**。这是非官方社区模组，需要自备游戏。

- [下载玩家安装包](https://github.com/Mojecy/Chronicon-Community-Mods/releases/download/v1.2.1-beta/Chronicon-Community-Mods-1.2.1-beta.zip)
- [GitHub 项目主页](https://github.com/Mojecy/Chronicon-Community-Mods) · [版本说明与校验值](https://github.com/Mojecy/Chronicon-Community-Mods/releases/tag/v1.2.1-beta)

退出游戏，解压玩家包，运行 `ChroniconMods.exe`。核对游戏目录，勾选组件，点「应用更改」，完成后从 Steam 启动。安装器未签名，运行前请核对下载包的 SHA-256。

- **开高刷**　系统选 120–240 Hz，游戏内打开垂直同步，使用单人单视角。
- **开简中 UI**　游戏语言选简体中文，把「HUD尺寸(自适应)」「物品栏尺寸(自适应)」「杂项文本尺寸」都调到 **4 倍**。模组会按分辨率调整实际大小。
- **想恢复原版**　退出游戏，在安装器点「恢复原版」。请保留游戏目录下的原版备份。安装器不改角色存档。启用过舒适预设的话，请单独点「还原设置」。

社区版 1.0、1.1 或 1.2 用户保留原备份和组件选择，点「应用更改」即可升级。若其他补丁改过游戏主程序或 `data.win`，请先用原工具还原。

**240 Hz 为实验性支持。** 台词跟随测试覆盖了 120、144、160、165 和 240 Hz 的 4K 离屏场景，实际屏幕输出仍需实机确认。

## 反馈

如果遇到文字重叠、台词抖动或怪物预警变化，请在 [GitHub Issues](https://github.com/Mojecy/Chronicon-Community-Mods/issues) 留下地图、技能、分辨率、刷新率和两个减光档位。请勿上传存档或游戏文件。
