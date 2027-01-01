"""Reference ranges on stock 1.63.2 build 27687625. Verify target circles,
warnings, representative hostile spells and shared constructors byte-for-byte."""
import struct,hashlib
def verify_protected(pe,meta=None):
    for r,n,h,name in PROTECTED:
        blob=bytearray(pe.get_data(r,n))
        if name=='buffLoop' and meta is not None:
            i=0x596bd4-r
            assert blob[i:i+5]==struct.pack('<Bi',232,meta['symbols']['v5Particles']-0x596bd9)
            blob[i:i+5]=bytes.fromhex('e8279a3202')
        assert hashlib.sha256(blob).hexdigest()==h,name
PROTECTED=(
    (0x1c4fee0,0x42b,"c7652eecd90bf3c723802d04bb5617d28a082d3a52bdabf6fd506d864a14d127","spellCreateTargetCircle"),
    (0x1c531f0,0x9a5,"8aab46a02f0d588ab77b42727482172c8f847adc10342091ec6448e3a6c4abdc","spellDrawTargetCircle"),
    (0x22666b0,0x499,"c9ca391a574da6ade63da3abdceb5024e1c9c17accfecc468bfd14ba6958b67a","obj_target_circle_Create_0"),
    (0x2266c30,0xb51,"0e858d349650c7d03ce2590151cdd156309abe32cffeb59b34213d19669f6764","obj_target_circle_Step_0"),
    (0x2266b50,0xd7,"59ad9c2f24145cb02a8aa7177ed9cd9f133aa4e122e7d27f5d6c4b8a22466b64","obj_target_circle_Alarm_1"),
    (0x2267790,0x455,"2237a8a6052eb25aef14172b7c2c38452d944a0906aa254270a3f37bbb4bc1fb","obj_target_circle_Draw_0"),
    (0x1858390,0x819,"84a27792efdd949d01287f9514a05bbf51d3e53b9c464e9fe3c050553cce6f50","playerPlayWarning"),
    (0x238f510,0xf18,"ea3d6a9c9171032ff7ab45cad0d4e02be6a1dcea096d2b44988aa2d0663924e9","spell_boss2_bolt_Step_0"),
    (0x24ff440,0x5ad,"106b0bd8e5e2efffd96d2ddc3ed141ed7701af87c5371fd16231f9a5063c5d2e","spell_holybolt_Other_13"),
    (0x7bf730,0x5a4,"1de94bebf93adc675d12e1ccc5cd142793d966676d824a0b3036d80dcc1743f7","effectHolyCreate"),
    (0xff0530,0x661c,"6c2ac5a3283be181f29e300396391ba1f149babdce647175b64fa03801e41363","killcountDoAttack"),
    (0x156f3a0,0xa8968,"578c85a3a9d3bb3669f588abbca10d0dbcea8852b15065076fe8fe1f13bc8f10","partSysIni"),
    (0x133b00,0xbb50,"48dc72c0f6a6f864b818b8ea89dafcc6696572598de5b1fe647be8d865e28f2b","actorDamage"),
    (0x58bd40,0x1601c,"07835e553659da0e8de8c6c86ef273704a527fe429f8b3431976f4692ce30663","buffLoop"),
    (0x156b300,0xb7f,"ac0f1f3c27815e475cf0238e5b26875d7659768b90d29cdca752262e9aba0580","part_create_nova"),
    (0x156a3f0,0xe0a,"ede9accebb2690238c7d72e33d118b353900c0e34191884dae65e50333748796","part_create_nova_simple"),
    (0x1568670,0xbaa,"0e5f9a76103344a6f7a0b4b2b870c3665a5580e95814d1abebf619c64d2c1ced","part_create_nova_colour"),
    (0x1569320,0xfc2,"81b81e2962af431df03c4f6b57c135c25b032eaf131075195f681a4936c92078","part_create_nova_simple_reverse"),
)
