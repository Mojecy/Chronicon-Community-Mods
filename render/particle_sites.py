"""Selected direct calls in Steam 27687625. RVAs relative to the PE image.
Only named player procs may use object 0. In particular, actorDamage, buffLoop,
monster scripts, shared creation functions and telegraphs are never sites.
At runtime, every object site also checks instance class and owner chain.
Plain particle callers must use a verified fixed-colour additive type.
"""
TARGETS = dict(fxGameNova=0x156b300,fxGameSimple=0x156a3f0,fxGameColour=0x1568670)
# Approved direct player triggers. Some of these run on the hit target.
# Expulsion/Splinters <- playerPassiveOnHit, Misfire <- playerPassiveOnCast,
# LightLance <- cast/OffensiveProtocols, OffensiveProtocols <- playerPassiveOnParry,
# MoltenVeins <- player thorns/powers. Judgment is power 2001 + mark 2032.
PLAYER = {
    0x1636866, # passiveExpulsionTrigger
    0x1636d15, # passiveExpulsionTrigger
    0x164e9bb, # passiveLightLanceTrigger
    0x1659dfb, # passiveMisfireTrigger
    0x165c6fe, # passiveMoltenVeinsTrigger
    0x165e7f8, # passiveOffensiveProtocolsTrigger
    0x165f195, # passiveOffensiveProtocolsTrigger
    0x1680b1e, # passiveSplintersTrigger
    0x1681fda, # passiveSplintersTrigger
    0x1683418, # passiveSplintersTrigger
    0x18c12ce, # playerPowerTrigger (Judgment only)
}
# RVA, object, adapter
RINGS = (
    (0x1636866,    0, "fxSimple"), # passiveExpulsionTrigger
    (0x1636d15,    0, "fxSimple"), # passiveExpulsionTrigger
    (0x164e9bb,    0, "fxSimple"), # passiveLightLanceTrigger
    (0x1659dfb,    0, "fxSimple"), # passiveMisfireTrigger
    (0x165c6fe,    0, "fxNova"), # passiveMoltenVeinsTrigger
    (0x165e7f8,    0, "fxSimple"), # passiveOffensiveProtocolsTrigger
    (0x165f195,    0, "fxSimple"), # passiveOffensiveProtocolsTrigger
    (0x1680b1e,    0, "fxNova"), # passiveSplintersTrigger
    (0x1681fda,    0, "fxNova"), # passiveSplintersTrigger
    (0x1683418,    0, "fxNova"), # passiveSplintersTrigger
    (0x18c12ce,    0, "fxSimple"), # playerPowerTrigger (Judgment only)
    (0x1eb4c08,  192, "fxRingColour"), # o_blast_arrow_Step_0
    (0x1f12d80,  221, "fxRingColour"), # o_holy_hammer_Other_13
    (0x207cd3e,  436, "fxSimple"), # obj_desecration_skull_Step_0
    (0x20f2f38,  556, "fxSimple"), # obj_lightlance_Other_13
    (0x20f3cfa,  556, "fxSimple"), # obj_lightlance_Other_13
    (0x2190464,  627, "fxNova"), # obj_MOAB_Step_0
    (0x223ae94,  790, "fxNova"), # obj_snowball_set_Step_0
    (0x2246cbe,  800, "fxSimple"), # obj_soullink_bomb_Step_0
    (0x225427d,  811, "fxNova"), # obj_spirit_of_torment_Alarm_1
    (0x231dfb4,  927, "fxNova"), # spell_axe_nova_Alarm_2
    (0x2320ebc,  928, "fxSimple"), # spell_backdraft_Other_10
    (0x240c10b, 1034, "fxSimple"), # spell_dragonstomp_Other_10
    (0x2411faa, 1036, "fxSimple"), # spell_dragonwarp_Other_11
    (0x2461b38, 1074, "fxRingColour"), # spell_fire_nova_Alarm_2
    (0x2485726, 1084, "fxNova"), # spell_flamewrath_Other_10
    (0x2495add, 1091, "fxRingColour"), # spell_frigidroar_Other_10
    (0x249c061, 1094, "fxNova"), # spell_frost_nova_Alarm_2
    (0x24ee146, 1127, "fxNova"), # spell_hellpit_Other_10
    (0x24f77fe, 1131, "fxSimple"), # spell_holy_grenade_Other_13
    (0x24fd201, 1134, "fxNova"), # spell_holy_nova_Alarm_2
    (0x25101b0, 1140, "fxSimple"), # spell_hungering_call_Other_10
    (0x254a25d, 1160, "fxSimple"), # spell_jetpack_jump_Other_11
    (0x254b03c, 1161, "fxRingColour"), # spell_jetpack_overload_Alarm_2
    (0x25aa121, 1194, "fxNova"), # spell_lightningnova_Alarm_2
    (0x25d0fe1, 1208, "fxSimple"), # spell_megachop_Alarm_2
    (0x25fd401, 1233, "fxSimple"), # spell_nova_generic_Alarm_2
    (0x2605b09, 1236, "fxNova"), # spell_overload_Other_10
    (0x2614c20, 1243, "fxNova"), # spell_poison_nova_Alarm_2
    (0x263dd91, 1253, "fxSimple"), # spell_precision_shot_Other_10
    (0x265623e, 1261, "fxRingColour"), # spell_ragerelease_Other_10
    (0x27e5de2, 1404, "fxNova"), # spell_winter_blast_Other_10
)

# RVA, object, stock tint for 5 args (zero for a supplied colour), API name index RVA
TRAILS = (
    (0x1eaa0d2,  188, 0xffffff, 0x3a1d5b8), # o_airsupport_Step_0 p_burn
    (0x1eaae51,  188, 0xffffff, 0x3a1d5b8), # o_airsupport_Step_0 p_dragonbomb
    (0x1eb1cdd,  191, 0x32b5ac, 0x3a1d5b8), # o_barrelbarrage_Step_0 p_poison
    (0x1eb4f19,  192, 0xffffff, 0x3a1d5b8), # o_blast_arrow_Step_0 p_freezingbreath
    (0x1ed638c,  201, 0x000000, 0x3a18f98), # o_cog_Step_0 p_burn
    (0x1ee65f9,  205, 0xffffff, 0x3a1d5b8), # o_dragmageddon_Step_0 p_burn
    (0x1ee7a24,  205, 0xffffff, 0x3a1d5b8), # o_dragmageddon_Step_0 p_dragonbomb
    (0x1ef877e,  210, 0xffffff, 0x3a1d5b8), # o_empowered_arrow_Step_0 p_piercing
    (0x1ef93f7,  210, 0xffffff, 0x3a1d5b8), # o_empowered_arrow_Step_0 p_razorwind
    (0x1f09e19,  218, 0xffffff, 0x3a1d5b8), # o_hellfire_Step_0 p_burn
    (0x1f113ed,  221, 0x000000, 0x3a12ec8), # o_holy_hammer_Step_0
    (0x1f19680,  226, 0xffffff, 0x3a1d5b8), # o_lightning_arrow_Alarm_1 p_thunder
    (0x1f27299,  229, 0xffffff, 0x3a1d5b8), # o_loose_blade_Alarm_1 p_sword1
    (0x1f31d16,  234, 0xffffff, 0x3a1d5b8), # o_nimbus_Alarm_1 p_thunder
    (0x1f49f11,  243, 0x000000, 0x3a18f98), # o_sawblade_Step_0 p_burn
    (0x1f5e5c5,  248, 0x000000, 0x3a18f98), # o_shield_exploding_Step_0 p_shieldtoss
    (0x1f662f4,  251, 0x000000, 0x3a18f98), # o_shield_toss_Step_0 p_holylight
    (0x1f66d72,  251, 0xffffff, 0x3a1d5b8), # o_shield_toss_Step_0 p_burn
    (0x1fa43a9,  270, 0xffffff, 0x3a1d5b8), # obj_artillery_bombard_Step_0 p_burn
    (0x2067db1,  420, 0xffffff, 0x3a1d5b8), # obj_cinderblast_Step_0 p_burn
    (0x207c661,  436, 0xffffff, 0x3a1d5b8), # obj_desecration_skull_Step_0 p_shadowd
    (0x207f595,  438, 0xffffff, 0x3a1d5b8), # obj_destrman_Step_0 p_burn
    (0x207ff3d,  438, 0xffffff, 0x3a1d5b8), # obj_destrman_Other_13 p_dragonbomb
    (0x20f3a1a,  556, 0xffffff, 0x3a1d5b8), # obj_lightlance_Other_13 p_freezingbreath
    (0x2190077,  627, 0xffffff, 0x3a1d5b8), # obj_MOAB_Step_0 p_hail_burst
    (0x224669a,  800, 0xffffff, 0x3a1d5b8), # obj_soullink_bomb_Step_0 p_lightning_spark
    (0x2256ba4,  811, 0xffbe00, 0x3a1d5b8), # obj_spirit_of_torment_Step_0 p_spirit
    (0x22f7021,  914, 0xffffff, 0x3a1d5b8), # spell_acidblast_Other_10 p_razorwind
    (0x2338a89,  936, 0x000000, 0x3a12ec8), # spell_bite_wolf_Other_10 p_bite
    (0x23416d6,  941, 0xffffff, 0x3a1d5b8), # spell_blazingfists_Alarm_1 p_burn
    (0x2342bed,  941, 0xffffff, 0x3a1d5b8), # spell_blazingfists_Other_10 p_burn
    (0x23b527e,  999, 0xffffff, 0x3a1d5b8), # spell_chop_Other_10 p_piercing
    (0x23baab1, 1001, 0xffffff, 0x3a1d5b8), # spell_cinderchop_Other_10 p_razorwind
    (0x23bef09, 1003, 0xffffff, 0x3a1d5b8), # spell_cleave_Other_10 p_piercing
    (0x240c9d7, 1034, 0xffffff, 0x3a1d5b8), # spell_dragonstomp_Other_10 p_punch
    (0x2411d30, 1036, 0xffffff, 0x3a1d5b8), # spell_dragonwarp_Other_11 p_thunder
    (0x246942a, 1078, 0xffffff, 0x3a1d5b8), # spell_firestorm_Alarm_2 p_burn_ground_small
    (0x24697ca, 1078, 0xffffff, 0x3a1d5b8), # spell_firestorm_Alarm_2 p_burn_ground
    (0x2469b66, 1078, 0xffffff, 0x3a1d5b8), # spell_firestorm_Alarm_2 p_burn_ground_small
    (0x2470e6f, 1080, 0xffffff, 0x3a1d5b8), # spell_fistsoffury_Alarm_1 p_piercing
    (0x24733a1, 1080, 0xffffff, 0x3a1d5b8), # spell_fistsoffury_Other_10 p_piercing
    (0x24788d1, 1082, 0xffffff, 0x3a1d5b8), # spell_flameroll_Step_1 p_burn
    (0x24baa31, 1108, 0x32b5ac, 0x3a1d5b8), # spell_gas_bomb_Step_0 p_poison
    (0x24c6193, 1111, 0xffffff, 0x3a1d5b8), # spell_glacialroll_Other_14 p_icicle
    (0x24d5e11, 1119, 0xffffff, 0x3a1d5b8), # spell_hack_Other_10 p_razorwind
    (0x24db31e, 1121, 0x000000, 0x3a18f98), # spell_hallucinative_gas_Other_10 p_poison3
    (0x24db714, 1121, 0x000000, 0x3a18f98), # spell_hallucinative_gas_Other_10 p_spore
    (0x24f5a01, 1131, 0xffffff, 0x3a1d5b8), # spell_holy_grenade_Step_0 p_holylight
    (0x25045d8, 1136, 0xffffff, 0x3a1d5b8), # spell_holylight_Alarm_1 p_holylightbeam
    (0x2505852, 1136, 0xffffff, 0x3a1d5b8), # spell_holylight_Step_0 p_holylightbeam
    (0x2508d30, 1138, 0xffffff, 0x3a1d5b8), # spell_holywarrior_bolt_Step_0 p_holylight
    (0x2521e82, 1148, 0xffffff, 0x3a1d5b8), # spell_icicles_Alarm_1 p_icicle
    (0x2534fa0, 1155, 0xffffff, 0x3a1d5b8), # spell_jab_new_Alarm_1 p_piercing
    (0x25363be, 1155, 0xffffff, 0x3a1d5b8), # spell_jab_new_Other_10 p_piercing
    (0x2536e30, 1156, 0xffffff, 0x3a1d5b8), # spell_jab_old_Alarm_1 p_piercing
    (0x253847d, 1156, 0xffffff, 0x3a1d5b8), # spell_jab_old_Other_10 p_piercing
    (0x254180e, 1159, 0x000000, 0x3a18f98), # spell_jetpack_boost_Step_0 p_poison
    (0x257ea83, 1180, 0xffffff, 0x3a1d5b8), # spell_lance_turret_fire_Step_0 p_holylight
    (0x2585c33, 1182, 0xffffff, 0x3a1d5b8), # spell_laser_drone_fire_Step_0 p_burn
    (0x26008a5, 1234, 0x000000, 0x3a18f98), # spell_open_heavens_Alarm_1 p_holylightbeam_long
    (0x266d1a3, 1270, 0x000000, 0x3a18f98), # spell_repair_protocols_Other_10 p_blessing
    (0x267449e, 1273, 0x800080, 0x3a1d5b8), # spell_ringofaffliction_Alarm_2 p_poison2
    (0x267485f, 1273, 0x32b5ac, 0x3a1d5b8), # spell_ringofaffliction_Alarm_2 p_poison3
    (0x2674be3, 1273, 0x800080, 0x3a1d5b8), # spell_ringofaffliction_Alarm_2 p_poison2
    (0x26750b9, 1273, 0x000000, 0x3a18f98), # spell_ringofaffliction_Alarm_2 p_reaper
    (0x2685d2f, 1281, 0xffffff, 0x3a1d5b8), # spell_ruin_Other_10 p_ruin
    (0x268692f, 1281, 0xffffff, 0x3a1d5b8), # spell_ruin_Other_10 p_ruin
    (0x2698a03, 1288, 0x000000, 0x3a18f98), # spell_searing_light_Alarm_1 p_holylightbeam_long
    (0x2699cbb, 1288, 0xffffff, 0x3a1d5b8), # spell_searing_light_Step_0 p_holylightbeam
    (0x272e1e1, 1353, 0xffffff, 0x3a1d5b8), # spell_takedown_Other_13 p_piercing
    (0x272f22f, 1353, 0xffffff, 0x3a1d5b8), # spell_takedown_Other_13 p_punch
    (0x27394c5, 1355, 0x000000, 0x3a18f98), # spell_templar_charge_Step_0 p_holylight
    (0x273a09f, 1355, 0x000000, 0x3a18f98), # spell_templar_charge_Step_0 p_shield1
    (0x2741f7e, 1356, 0x000000, 0x3a18f98), # spell_templar_slice_Step_0 p_holylight
    (0x274a85a, 1357, 0x000000, 0x3a18f98), # spell_templar_tackle_Step_0 p_holylight
    (0x274b307, 1357, 0x000000, 0x3a18f98), # spell_templar_tackle_Step_0 p_shield2
    (0x2768c28, 1364, 0xffffff, 0x3a1d5b8), # spell_thunder_shot_Alarm_1 p_thunder
    (0x2774b08, 1368, 0xffffff, 0x3a1d5b8), # spell_thunderingroar_Other_10 p_thunder
    (0x27756eb, 1368, 0xffffff, 0x3a1d5b8), # spell_thunderingroar_Other_10 p_thunder
    (0x2793fdf, 1377, 0x32b5ac, 0x3a1d5b8), # spell_toxic_storm_Alarm_2 p_poison3
    (0x279431a, 1377, 0xffffff, 0x3a1d5b8), # spell_toxic_storm_Alarm_2 p_razorwind
    (0x27ca266, 1397, 0xffffff, 0x3a1d5b8), # spell_vortex_strike_Alarm_1 p_holy_glow
    (0x27e5a0a, 1404, 0xffffff, 0x3a1d5b8), # spell_winter_blast_Other_10 p_icicle
    (0x27e7bc2, 1405, 0x000000, 0x3a18f98), # spell_winter_blizzard_Alarm_1 p_razorwind
)

def sites():
    assert {a for a,k,_ in RINGS if not k} == PLAYER
    scripts = {'fxNova':('fxGameNova',8),'fxSimple':('fxGameSimple',8),'fxRingColour':('fxGameColour',9)}
    for a,k,w in RINGS:
        name,n=scripts[w]
        yield a,k,w,name,n,0,0
    for a,k,tint,api in TRAILS:
        assert k and (api==0x3a1d5b8 if tint else api in (0x3a12ec8,0x3a18f98))
        yield a,k,'fxTrail','dispatch',5 if tint else 6,tint,api

def table():
    entries=sorted(sites())
    assert len(entries)==len({v[0] for v in entries})
    return ''.join(f'{{0x{a+5:x}u,{k},{argc},0x{tint:x}u}},\n' for a,k,w,name,argc,tint,api in entries)
