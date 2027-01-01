# 1.2.3 RC5 特效调用清单

## RC5 新增路径

| 功能 | RVA | 生效条件 |
|---|---|---|
| 神圣火焰 | 0x596bd4、0x151891 | 逐目标调用只读外层光环持有者。脚下光环另匹配精灵 104、第 16 帧及颜色。保留闪炎战锤分支和公共燃烧 |
| 嘲讽 | 0x2640def、0x2640247、0x1c5ff77、0x1c601e7 | 收缩圈匹配施法者。连线仅匹配创建时绑定且仍存活的 252 实例。同一条线的重复提交共用衰减 |
| 奉献、炎辉之路 | 0x1eddfe3、0x209e153 | 治疗区只调整已确认玩家的火星。火坑 493 还需技能编号 263 和活跃玩家来源 |
| 技能灯 | 0x10149ee | 延续技能光源分流并增加以上嘲讽、连线及炎辉之路。环境与人物照明参数保留 |
| 怪物熔岩池 | 0x2758b3e、0x20ebd9e | 默认关闭。跟踪 1361 原版脚本返回的警示圈 822。在活跃池、归属、半径、警示圈可用性和重叠条件全部通过时只调整第二层柔光，原 0.2 系数降至 0.1。预警函数照常执行，主层 0x20eb8ae 保持原样 |

## 动态限亮

仅限已确认的 10% 和 25% 友方通道。每个 64×64 世界格查询邻近八格。以档位处理后的最大颜色通道为权重，同类效果的两路共同计数。以 SYSTEM Begin Step 为逻辑边界，四帧历史累计达到 384 时加入封顶为 192 的余量，密集爆发从第 5 帧起保留逐步降低的影响，至第 15 帧清除。新星从累计值超过 64 起每增加 32 再折半一档。其他类别使用 128 和 64。高密度下重复加色粒子可以衰减至黑色。未删除发射、伤害判定或更新事件。

灯光按每次 lightingUpdate 计数，线条按场景计数。两者均保留每路首个效果。相机插帧不额外推进粒子逻辑时钟。来源缺失、预警不可靠、坐标无效或哈希桶满时，保留原参数或回退到基础减光。未全局修改敌方、陷阱、冰坑、毒池及共用渐变。

## 沿用的 RC4 调用清单

下表按游戏 1.63.2 的内部调用位置计数。一个技能可以有多个调用，同一个对象也可能由多个技能创建。技能名只作定位提示，是否减光取决于运行时来源和调用位置。没有覆盖所有技能的全部图层。

## 劝化骑

劝化光弹的绘制位于 0x250b858。战锤主体沿用 0x1f13360。对象 1134、1138 补入技能光源分类。神圣新星与敌方同色粒子共用素材，只处理确认的友方调用。驱逐有两处玩家触发点，审判爆炸限于女神化身对应分支。

## 装备触发的地狱火雨

词条「地狱火」通过 spell_hellfire（1126）生成 o_hellfire（218）。火球绘制位于 0x1f0ae10，拖尾见下表，两个对象的照明共用已有的光源减光逻辑。爆闪对象 491 仅在创建时记录了有效来源且实例地址和编号都匹配时沿用该来源。怪物和来源不明的火雨保持原参数。

每次场景绘制按 64×64 世界坐标划格，自身与召唤物、飞行与爆闪分别计数。10% 档每格每类最多画 2 次，25% 档最多 4 次。50% 及以上绘制全部。跳过重复的飞行绘制时同时省去混合模式和过滤状态切换。场景外、嵌套绘制、无效坐标或计数表已满时保留绘制。火雨的命中、伤害、减速和粒子生成仍由原事件处理。

## 126 个粒子调用

包括 42 个新星或爆发和 84 个直接粒子调用。对象路径要求有效归属、目标指向敌方和施法者阵营一致。玩家专属路径按脚本分支识别，命中的怪物可能是当前执行对象。加色粒子沿原色比例缩放，不改粒子数量、位置、速度、半径、伤害或判定。部分渐变粒子、非加色烟尘、来源不明和共用受击路径保持原样。

| RVA | 效果示例 | 事件或脚本 | 对象 | 调整 |
| --- | --- | --- | --- | --- |
| 0x1636866 | 驱逐 | passiveExpulsionTrigger | 玩家专属 | 指定色新星 |
| 0x1636d15 | 驱逐 | passiveExpulsionTrigger | 玩家专属 | 指定色新星 |
| 0x164e9bb | 光芒之矛 | passiveLightLanceTrigger | 玩家专属 | 指定色新星 |
| 0x1659dfb | 炸膛 | passiveMisfireTrigger | 玩家专属 | 指定色新星 |
| 0x165c6fe | 熔火岩脉 | passiveMoltenVeinsTrigger | 玩家专属 | 白色新星 |
| 0x165e7f8 | 进攻协议 | passiveOffensiveProtocolsTrigger | 玩家专属 | 指定色新星 |
| 0x165f195 | 进攻协议 | passiveOffensiveProtocolsTrigger | 玩家专属 | 指定色新星 |
| 0x1680b1e | 裂片 | passiveSplintersTrigger | 玩家专属 | 白色新星 |
| 0x1681fda | 裂片 | passiveSplintersTrigger | 玩家专属 | 白色新星 |
| 0x1683418 | 裂片 | passiveSplintersTrigger | 玩家专属 | 白色新星 |
| 0x18c12ce | 女神化身审判爆炸 | playerPowerTrigger | 玩家专属 | 指定色新星 |
| 0x1eaa0d2 | 空中支援 | o_airsupport_Step_0 | 188 | 固定色粒子 |
| 0x1eaae51 | 空中支援 | o_airsupport_Step_0 | 188 | 固定色粒子 |
| 0x1eb1cdd | 毒桶阵列 | o_barrelbarrage_Step_0 | 191 | 固定色粒子 |
| 0x1eb4c08 | 霜爆之箭 | o_blast_arrow_Step_0 | 192 | 指定色新星 |
| 0x1eb4f19 | 霜爆之箭 | o_blast_arrow_Step_0 | 192 | 固定色粒子 |
| 0x1ed638c | p_burn | o_cog_Step_0 | 201 | 指定色粒子 |
| 0x1ee65f9 | 龙之天劫 | o_dragmageddon_Step_0 | 205 | 固定色粒子 |
| 0x1ee7a24 | 龙之天劫 | o_dragmageddon_Step_0 | 205 | 固定色粒子 |
| 0x1ef877e | 终极射击 | o_empowered_arrow_Step_0 | 210 | 固定色粒子 |
| 0x1ef93f7 | 终极射击 | o_empowered_arrow_Step_0 | 210 | 固定色粒子 |
| 0x1f09e19 | 地狱火雨拖尾 | o_hellfire_Step_0 | 218 | 固定色粒子 |
| 0x1f113ed | 战锤拖尾 | o_holy_hammer_Step_0 | 221 | 指定色粒子 |
| 0x1f12d80 | 神圣战锤命中分支 | o_holy_hammer_Other_13 | 221 | 指定色新星 |
| 0x1f19680 | 闪电箭 | o_lightning_arrow_Alarm_1 | 226 | 固定色粒子 |
| 0x1f27299 | 游荡之刃 | o_loose_blade_Alarm_1 | 229 | 固定色粒子 |
| 0x1f31d16 | 雷云 | o_nimbus_Alarm_1 | 234 | 固定色粒子 |
| 0x1f49f11 | p_burn | o_sawblade_Step_0 | 243 | 指定色粒子 |
| 0x1f5e5c5 | 爆破盾击 | o_shield_exploding_Step_0 | 248 | 指定色粒子 |
| 0x1f662f4 | p_holylight | o_shield_toss_Step_0 | 251 | 指定色粒子 |
| 0x1f66d72 | p_burn | o_shield_toss_Step_0 | 251 | 固定色粒子 |
| 0x1fa43a9 | 炮轰 | obj_artillery_bombard_Step_0 | 270 | 固定色粒子 |
| 0x2067db1 | 烬爆 | obj_cinderblast_Step_0 | 420 | 固定色粒子 |
| 0x207c661 | 亵渎 | obj_desecration_skull_Step_0 | 436 | 固定色粒子 |
| 0x207cd3e | 亵渎 | obj_desecration_skull_Step_0 | 436 | 指定色新星 |
| 0x207f595 | 战术毁灭 | obj_destrman_Step_0 | 438 | 固定色粒子 |
| 0x207ff3d | 战术毁灭 | obj_destrman_Other_13 | 438 | 固定色粒子 |
| 0x20f2f38 | 光芒之矛 | obj_lightlance_Other_13 | 556 | 指定色新星 |
| 0x20f3a1a | 光芒之矛 | obj_lightlance_Other_13 | 556 | 固定色粒子 |
| 0x20f3cfa | 光芒之矛 | obj_lightlance_Other_13 | 556 | 指定色新星 |
| 0x2190077 | 高威力空爆弹 | obj_MOAB_Step_0 | 627 | 固定色粒子 |
| 0x2190464 | 高威力空爆弹 | obj_MOAB_Step_0 | 627 | 白色新星 |
| 0x223ae94 | 雪暴 | obj_snowball_set_Step_0 | 790 | 白色新星 |
| 0x224669a | 灵魂链接 | obj_soullink_bomb_Step_0 | 800 | 固定色粒子 |
| 0x2246cbe | 灵魂链接 | obj_soullink_bomb_Step_0 | 800 | 指定色新星 |
| 0x225427d | 痛苦霜灵 | obj_spirit_of_torment_Alarm_1 | 811 | 白色新星 |
| 0x2256ba4 | 痛苦霜灵 | obj_spirit_of_torment_Step_0 | 811 | 固定色粒子 |
| 0x22f7021 | 酸性爆发 | spell_acidblast_Other_10 | 914 | 固定色粒子 |
| 0x231dfb4 | 战斧新星 | spell_axe_nova_Alarm_2 | 927 | 白色新星 |
| 0x2320ebc | 反向气流 | spell_backdraft_Other_10 | 928 | 指定色新星 |
| 0x2338a89 | 守望者狼召唤物攻击 | spell_bite_wolf_Other_10 | 936 | 指定色粒子 |
| 0x23416d6 | 火光拳 | spell_blazingfists_Alarm_1 | 941 | 固定色粒子 |
| 0x2342bed | 火光拳 | spell_blazingfists_Other_10 | 941 | 固定色粒子 |
| 0x23b527e | 砍击 | spell_chop_Other_10 | 999 | 固定色粒子 |
| 0x23baab1 | 碎裂煤渣 | spell_cinderchop_Other_10 | 1001 | 固定色粒子 |
| 0x23bef09 | 顺势劈 | spell_cleave_Other_10 | 1003 | 固定色粒子 |
| 0x240c10b | 龙之践踏 | spell_dragonstomp_Other_10 | 1034 | 指定色新星 |
| 0x240c9d7 | 龙之践踏 | spell_dragonstomp_Other_10 | 1034 | 固定色粒子 |
| 0x2411d30 | 龙之折跃 | spell_dragonwarp_Other_11 | 1036 | 固定色粒子 |
| 0x2411faa | 龙之折跃 | spell_dragonwarp_Other_11 | 1036 | 指定色新星 |
| 0x2461b38 | 火焰新星 | spell_fire_nova_Alarm_2 | 1074 | 指定色新星 |
| 0x246942a | 火焰风暴 | spell_firestorm_Alarm_2 | 1078 | 固定色粒子 |
| 0x24697ca | 火焰风暴 | spell_firestorm_Alarm_2 | 1078 | 固定色粒子 |
| 0x2469b66 | 火焰风暴 | spell_firestorm_Alarm_2 | 1078 | 固定色粒子 |
| 0x2470e6f | 狂怒拳 | spell_fistsoffury_Alarm_1 | 1080 | 固定色粒子 |
| 0x24733a1 | 狂怒拳 | spell_fistsoffury_Other_10 | 1080 | 固定色粒子 |
| 0x24788d1 | 烈焰滚翻 | spell_flameroll_Step_1 | 1082 | 固定色粒子 |
| 0x2485726 | 烈焰狂怒 | spell_flamewrath_Other_10 | 1084 | 白色新星 |
| 0x2495add | 寒冬咆哮 | spell_frigidroar_Other_10 | 1091 | 指定色新星 |
| 0x249c061 | 霜冻新星 | spell_frost_nova_Alarm_2 | 1094 | 白色新星 |
| 0x24baa31 | 毒气炸弹 | spell_gas_bomb_Step_0 | 1108 | 固定色粒子 |
| 0x24c6193 | 冰川翻滚 | spell_glacialroll_Other_14 | 1111 | 固定色粒子 |
| 0x24d5e11 | 斧砍 | spell_hack_Other_10 | 1119 | 固定色粒子 |
| 0x24db31e | 幻觉毒气 | spell_hallucinative_gas_Other_10 | 1121 | 指定色粒子 |
| 0x24db714 | 幻觉毒气 | spell_hallucinative_gas_Other_10 | 1121 | 指定色粒子 |
| 0x24ee146 | 地狱坑 | spell_hellpit_Other_10 | 1127 | 白色新星 |
| 0x24f5a01 | 神圣手雷 | spell_holy_grenade_Step_0 | 1131 | 固定色粒子 |
| 0x24f77fe | 神圣手雷 | spell_holy_grenade_Other_13 | 1131 | 指定色新星 |
| 0x24fd201 | 神圣新星 | spell_holy_nova_Alarm_2 | 1134 | 白色新星 |
| 0x25045d8 | 神圣之光 | spell_holylight_Alarm_1 | 1136 | 固定色粒子 |
| 0x2505852 | 神圣之光 | spell_holylight_Step_0 | 1136 | 固定色粒子 |
| 0x2508d30 | 劝化光弹等 | spell_holywarrior_bolt_Step_0 | 1138 | 固定色粒子 |
| 0x25101b0 | 饥渴之嚎 | spell_hungering_call_Other_10 | 1140 | 指定色新星 |
| 0x2521e82 | 冰锥 | spell_icicles_Alarm_1 | 1148 | 固定色粒子 |
| 0x2534fa0 | 戳拳 | spell_jab_new_Alarm_1 | 1155 | 固定色粒子 |
| 0x25363be | 戳拳 | spell_jab_new_Other_10 | 1155 | 固定色粒子 |
| 0x2536e30 | 同伴旧戳拳 | spell_jab_old_Alarm_1 | 1156 | 固定色粒子 |
| 0x253847d | 同伴旧戳拳 | spell_jab_old_Other_10 | 1156 | 固定色粒子 |
| 0x254180e | 背包加速 | spell_jetpack_boost_Step_0 | 1159 | 指定色粒子 |
| 0x254a25d | 喷气跳跃 | spell_jetpack_jump_Other_11 | 1160 | 指定色新星 |
| 0x254b03c | 喷气过载 | spell_jetpack_overload_Alarm_2 | 1161 | 指定色新星 |
| 0x257ea83 | 长枪哨塔 | spell_lance_turret_fire_Step_0 | 1180 | 固定色粒子 |
| 0x2585c33 | 激光无人机或同伴技能 | spell_laser_drone_fire_Step_0 | 1182 | 固定色粒子 |
| 0x25aa121 | 闪电新星 | spell_lightningnova_Alarm_2 | 1194 | 白色新星 |
| 0x25d0fe1 | 百万重劈 | spell_megachop_Alarm_2 | 1208 | 指定色新星 |
| 0x25fd401 | 通用新星的友方分支 | spell_nova_generic_Alarm_2 | 1233 | 指定色新星 |
| 0x26008a5 | 天国之门 | spell_open_heavens_Alarm_1 | 1234 | 指定色粒子 |
| 0x2605b09 | 过载 | spell_overload_Other_10 | 1236 | 白色新星 |
| 0x2614c20 | 剧毒新星 | spell_poison_nova_Alarm_2 | 1243 | 白色新星 |
| 0x263dd91 | 精确射击 | spell_precision_shot_Other_10 | 1253 | 指定色新星 |
| 0x265623e | 怒气释放 | spell_ragerelease_Other_10 | 1261 | 指定色新星 |
| 0x266d1a3 | 修复协议 | spell_repair_protocols_Other_10 | 1270 | 指定色粒子 |
| 0x267449e | 苦难折磨 | spell_ringofaffliction_Alarm_2 | 1273 | 固定色粒子 |
| 0x267485f | 苦难折磨 | spell_ringofaffliction_Alarm_2 | 1273 | 固定色粒子 |
| 0x2674be3 | 苦难折磨 | spell_ringofaffliction_Alarm_2 | 1273 | 固定色粒子 |
| 0x26750b9 | 苦难折磨 | spell_ringofaffliction_Alarm_2 | 1273 | 指定色粒子 |
| 0x2685d2f | 霜腐 | spell_ruin_Other_10 | 1281 | 固定色粒子 |
| 0x268692f | 霜腐 | spell_ruin_Other_10 | 1281 | 固定色粒子 |
| 0x2698a03 | 圣印之光 | spell_searing_light_Alarm_1 | 1288 | 指定色粒子 |
| 0x2699cbb | 圣印之光 | spell_searing_light_Step_0 | 1288 | 固定色粒子 |
| 0x272e1e1 | 势不可挡 | spell_takedown_Other_13 | 1353 | 固定色粒子 |
| 0x272f22f | 势不可挡 | spell_takedown_Other_13 | 1353 | 固定色粒子 |
| 0x27394c5 | 冲锋 | spell_templar_charge_Step_0 | 1355 | 指定色粒子 |
| 0x273a09f | 冲锋 | spell_templar_charge_Step_0 | 1355 | 指定色粒子 |
| 0x2741f7e | 切割 | spell_templar_slice_Step_0 | 1356 | 指定色粒子 |
| 0x274a85a | 切入 | spell_templar_tackle_Step_0 | 1357 | 指定色粒子 |
| 0x274b307 | 切入 | spell_templar_tackle_Step_0 | 1357 | 指定色粒子 |
| 0x2768c28 | 雷鸣射击 | spell_thunder_shot_Alarm_1 | 1364 | 固定色粒子 |
| 0x2774b08 | 雷霆之吼 | spell_thunderingroar_Other_10 | 1368 | 固定色粒子 |
| 0x27756eb | 雷霆之吼 | spell_thunderingroar_Other_10 | 1368 | 固定色粒子 |
| 0x2793fdf | 毒素风暴 | spell_toxic_storm_Alarm_2 | 1377 | 固定色粒子 |
| 0x279431a | 毒素风暴 | spell_toxic_storm_Alarm_2 | 1377 | 固定色粒子 |
| 0x27ca266 | 涡流打击 | spell_vortex_strike_Alarm_1 | 1397 | 固定色粒子 |
| 0x27e5a0a | 寒冬爆发 | spell_winter_blast_Other_10 | 1404 | 固定色粒子 |
| 0x27e5de2 | 寒冬爆发 | spell_winter_blast_Other_10 | 1404 | 白色新星 |
| 0x27e7bc2 | 暴风雪 | spell_winter_blizzard_Alarm_1 | 1405 | 指定色粒子 |

## 原版对照

下列函数的完整起始位置、长度及原版 SHA-256 记录在 render/protected_fx.py。四种减光模板都核对了这些函数。检测覆盖指定函数，对其他地图、怪物和同屏效果仍需实机观察。

| RVA | 函数 |
| --- | --- |
| 0x1c4fee0 | spellCreateTargetCircle |
| 0x1c531f0 | spellDrawTargetCircle |
| 0x22666b0 | obj_target_circle_Create_0 |
| 0x2266c30 | obj_target_circle_Step_0 |
| 0x2266b50 | obj_target_circle_Alarm_1 |
| 0x2267790 | obj_target_circle_Draw_0 |
| 0x1858390 | playerPlayWarning |
| 0x238f510 | spell_boss2_bolt_Step_0 |
| 0x24ff440 | spell_holybolt_Other_13 |
| 0x7bf730 | effectHolyCreate |
| 0xff0530 | killcountDoAttack |
| 0x156f3a0 | partSysIni |
| 0x133b00 | actorDamage |
| 0x58bd40 | buffLoop |
| 0x156b300 | part_create_nova |
| 0x156a3f0 | part_create_nova_simple |
| 0x1568670 | part_create_nova_colour |
| 0x1569320 | part_create_nova_simple_reverse |
